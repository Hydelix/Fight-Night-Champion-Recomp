#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <zstd.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace app {
namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<unsigned char>;
using U64 = uint64_t;
constexpr size_t block = 65536;
constexpr U64 maxBytes = 10ull << 30;
void require(bool ok, const char* msg = "Invalid or unsupported ZArchive v1. Check your dump.") {
    if (!ok) throw std::runtime_error(msg);
}
U64 be(const Bytes& b, size_t i, size_t n = 4) {
    require(i <= b.size() && n <= b.size()-i);
    U64 v=0;
    while (n--) v = (v << 8) | b[i++];
    return v;
}

struct Cancel {};
struct Progress {
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IProgressDialog* ui = nullptr;
    DWORD last = 0;
    Progress() {
        if (SUCCEEDED(CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(&ui)))) {
            ui->SetTitle(L"Fight Night Champion");
            ui->StartProgressDialog(nullptr, nullptr, PROGDLG_AUTOTIME | PROGDLG_NOMINIMIZE, nullptr);
        }
    }
    void step(const wchar_t* label, U64 pos, U64 total) {
        if (!ui || (pos && pos < total && GetTickCount()-last < 150)) return;
        last = GetTickCount();
        if (ui->HasUserCancelled()) throw Cancel{};
        ui->SetLine(1,label,FALSE,nullptr);
        ui->SetProgress64(pos,total);
    }
    ~Progress() {
        if (ui) { ui->StopProgressDialog(); ui->Release(); }
        if (SUCCEEDED(com)) CoUninitialize();
    }
};

struct Hash {
    BCRYPT_HASH_HANDLE h = nullptr;
    Hash() {
        require(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE,&h,nullptr,0,nullptr,0,0)>=0);
    }
    ~Hash() { BCryptDestroyHash(h); }
    void add(Bytes& buf) {
        require(BCryptHashData(h,buf.data(),static_cast<ULONG>(buf.size()),0)>=0);
    }
    std::array<unsigned char,32> finish() {
        std::array<unsigned char,32> digest{};
        require(BCryptFinishHash(h,digest.data(),32,0)>=0);
        return digest;
    }
};

struct Reader {
    std::ifstream stream;
    U64 size;
    explicit Reader(const fs::path& path) : stream(path,std::ios::binary),size(fs::file_size(path)) {
        require(stream.good(),"Cannot open archive. Check permissions.");
    }
    Bytes read(U64 pos,U64 len) {
        require(pos<=size && len<=size-pos && len<=16*1024*1024);
        Bytes data(len);
        stream.seekg(pos);
        require(bool(stream.read(reinterpret_cast<char*>(data.data()),len)),"Archive read failed.");
        return data;
    }
};

void validateGame(const fs::path& root) {
    require(fs::is_regular_file(root/"default.xex") && fs::is_regular_file(root/"options.viv")
            && fs::is_directory(root/"data") && fs::is_directory(root/"databigs"),
            "Missing game files. Use a complete dump with default.xex at its root.");
    Reader xex(root/"default.xex");
    Hash hash;
    for(U64 pos=0;pos<xex.size;pos+=1048576) {
        auto data=xex.read(pos,std::min<U64>(xex.size-pos,1048576));
        hash.add(data);
    }
    std::string hex;
    for(auto c: hash.finish()) {
        const char* digits="0123456789abcdef";
        hex+=digits[c>>4]; hex+=digits[c&15];
    }
    require(hex=="90a698c71aa714e383ce092750ce767e07145f1ca38d8a9c9b3bd8005ea29ff6",
            "Unsupported default.xex. Check the revision in READ ME FIRST.txt.");
}

void extract(const fs::path& path, const fs::path& stage) {
    Progress progress;
    Reader archive(path);
    require(archive.size>=144 && archive.size<=maxBytes);
    auto footer=archive.read(archive.size-144,144);
    require(be(footer,140)==0x169f52d6 && be(footer,136)==0x61bf3a01 &&
            be(footer,128,8)==archive.size && be(footer,0,8)==0);
    const U64 payload=be(footer,8,8);
    require(payload<=archive.size-144);
    auto table=[&](int i){return archive.read(be(footer,i*16,8),be(footer,i*16+8,8));};
    auto offsets=table(1),names=table(2),nodes=table(3);
    require(offsets.size()%40==0 && offsets.size()<=500000 && nodes.size()%16==0 &&
            !nodes.empty() && nodes.size()<=1600000 && !(be(nodes,0)>>31));
    struct File {fs::path path; U64 start,length;};
    std::vector<File> files;
    std::set<size_t> visited;
    U64 total=0;
    std::function<void(size_t,fs::path,unsigned)> visit=[&](size_t i,fs::path dir,unsigned depth) {
        require(i<nodes.size()/16 && depth<32 && visited.insert(i).second);
        auto tag=be(nodes,i*16), a=be(nodes,i*16+4), b=be(nodes,i*16+8), hi=be(nodes,i*16+12);
        if(i) {
            size_t p=tag&0x7fffffff, len=be(names,p,1);
            require(len && len<128 && p+1+len<=names.size());
            std::string s(reinterpret_cast<const char*>(names.data()+p+1),len);
            require(s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_$() .-")==s.npos
                    && s.back()!='.' && s.back()!=' ');
            auto stem=s.substr(0,s.find('.'));
            while(!stem.empty() && stem.back()==' ') stem.pop_back();
            for(char& c:stem) c=static_cast<char>(toupper(c));
            require(stem!="CON" && stem!="PRN" && stem!="AUX" && stem!="NUL" &&
                    !(stem.size()==4 && (stem.starts_with("COM")||stem.starts_with("LPT")) && isdigit(stem[3])));
            dir/=s;
            require(dir.native().size()<512);
        }
        if(tag>>31) {
            U64 start=a+((hi&65535)<<32), len=b+((hi>>16)<<32);
            require(len<=maxBytes-total && start<=maxBytes-len);
            total+=len;
            files.push_back({dir,start,len});
        } else {
            require(a+b<=nodes.size()/16);
            for(size_t n=0;n<b;++n) visit(a+n,dir,depth+1);
        }
    };
    visit(0,{},0);
    require(total>0);
    require(fs::space(stage).available>total+(1ull<<30),"Free more disk space for the game files and compiler.");
    Hash hash;
    for(U64 pos=0;pos<archive.size-144;pos+=4194304) {
        progress.step(L"Checking your .zar archive",pos,archive.size);
        auto buf=archive.read(pos,std::min<U64>(4194304,archive.size-144-pos));
        hash.add(buf);
    }
    auto zeroed=footer;
    std::fill_n(zeroed.begin()+96,32,0);
    hash.add(zeroed);
    auto digest=hash.finish();
    require(std::equal(digest.begin(),digest.end(),footer.begin()+96),"Archive checksum failed. Check your .zar file.");

    std::sort(files.begin(),files.end(),[](const File& a,const File& b){return a.start<b.start;});
    U64 done=0;
    Bytes decoded(block);
    for(auto& file:files) {
        const auto dest=stage/file.path;
        fs::create_directories(dest.parent_path());
        require(!fs::exists(dest),"Duplicate file in archive.");
        std::ofstream out(dest,std::ios::binary);
        for(U64 pos=file.start;pos<file.start+file.length;) {
            progress.step(L"Extracting game files",done,total);
            const auto index=pos/block, skip=pos%block, row=(index/16)*40;
            U64 offset=be(offsets,row,8);
            require(offset<=payload);
            auto sizeAt=[&](size_t j){return 1+be(offsets,row+8+2*j,2);};
            for(size_t j=0;j<index%16;++j) offset+=sizeAt(j);
            U64 size=sizeAt(index%16);
            require(offset+size<=payload);
            auto raw=archive.read(offset,size);
            auto data=raw.data();
            if(size!=block) {
                size=ZSTD_decompress(decoded.data(),block,data,size);
                require(!ZSTD_isError(size));
                data=decoded.data();
            }
            require(skip<size);
            auto bytes=std::min<U64>(size-skip,file.start+file.length-pos);
            out.write(reinterpret_cast<const char*>(data+skip),bytes);
            pos+=bytes;
            done+=bytes;
        }
        out.close();
        require(bool(out),"Could not write game files. Check disk space and folder permissions.");
    }
    progress.step(L"Verifying the game",total,total);
    validateGame(stage);
}

void prepare(fs::path& assets) {
    if(fs::exists(assets/"default.xex")) return;
    const auto target=assets/"extracted";
    if(fs::exists(target)) {
        validateGame(target);
        assets=target;
        return;
    }
    fs::path archive;
    for(const auto& item:fs::directory_iterator(assets)) {
        if(!item.is_regular_file() || _wcsicmp(item.path().extension().c_str(),L".zar")) continue;
        require(archive.empty(),"Multiple .zar files found. Leave only one game archive inside assets.");
        archive=item.path();
    }
    if(archive.empty()) return;
    // Only publish a complete directory. Never modify an existing destination or archive.
    auto stage=assets/(L".extract-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    require(fs::create_directory(stage),"Could not create a temporary folder in assets.");
    try {
        extract(archive,stage);
        fs::rename(stage,target);
    } catch(...) {
        std::error_code ignored;
        fs::remove_all(stage,ignored);
        throw;
    }
    assets=target;
}
} // namespace

bool PrepareZArchive(std::filesystem::path& assets) {
    try { prepare(assets); return true; }
    catch(const Cancel&) { return false; }
    catch(const std::exception& e) {
        MessageBoxA(nullptr,e.what(),"Fight Night Champion - Game files",MB_ICONERROR);
        return false;
    }
}
} // namespace app
