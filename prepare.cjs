// FNC ZArchive v1, Node 24+. Keep the source read-only. Never execute disc files.
const fs = require('node:fs'), path = require('node:path');
const { zstdDecompressSync } = require('node:zlib');
const { createHash } = require('node:crypto');
const assert = require('node:assert/strict');
process.chdir(__dirname);
function validate(dir) {
  const file=path.join(dir,'default.xex');
  assert(fs.existsSync(file),'Missing assets/default.xex. Check folder nesting in README.md.');
  assert.equal(createHash('sha256').update(fs.readFileSync(file)).digest('hex'),
    '90a698c71aa714e383ce092750ce767e07145f1ca38d8a9c9b3bd8005ea29ff6','Unsupported default.xex revision');
  for(const p of ['data','databigs','options.viv'])
    assert(fs.existsSync(path.join(dir,p)),'Incomplete dump. Missing '+p);
  console.log('Supported executable and required top-level paths found.');
}
if(fs.existsSync('assets')) {
  validate('assets');
  process.exit(0);
}
const archives=fs.existsSync('input')?fs.readdirSync('input').filter(n=>/\.zar$/i.test(n)):[];
assert.equal(archives.length,1,'Provide assets/default.xex and its data or exactly one input/*.zar. See README.md.');
const fd=fs.openSync(path.join('input',archives[0]),'r');
const length = fs.fstatSync(fd).size;
function read(pos, n) {
  assert(pos >= 0 && n >= 0 && pos+n <= length && n < 16777216);
  const b = Buffer.alloc(n);
  assert.equal(fs.readSync(fd, b, 0, n, pos), n);
  return b;
}
const footer = read(length - 144, 144);
const u64 = (b,p) => Number(b.readBigUInt64BE(p));
assert.equal(footer.readUInt32BE(140), 0x169f52d6);
assert.equal(footer.readUInt32BE(136), 0x61bf3a01);
assert.equal(u64(footer,128), length);
const table = i => read(u64(footer,16*i),u64(footer,16*i+8));
const offsets = table(1), names = table(2), nodes = table(3);
const sizes = [], starts = [];
for (let i=0; i<offsets.length; i+=40) {
  let pos = u64(offsets,i);
  for(let j=0;j<16;j++){
    const size = offsets.readUInt16BE(i+8+2*j)+1;
    starts.push(pos);
    sizes.push(size);
    pos+=size;
  }
}
const visited = new Set(), files = [];
function visit(n, dir) {
  assert(!visited.has(n) && n*16 < nodes.length);
  visited.add(n);
  const [tag,a,b,hi] = [0,4,8,12].map(i=>nodes.readUInt32BE(n*16+i));
  let rel=dir;
  if(n) {
    const p = tag & 0x7fffffff, len=names[p];
    assert(len && len<128);
    const name=names.toString('utf8',p+1,p+1+len);
    assert(/^[a-zA-Z0-9_$() .-]+$/.test(name) && !/[. ]$/.test(name),name);
    assert(!/^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\.|$)/i.test(name));
    rel=path.join(dir,name);
  }
  if(tag>>>31) files.push({rel,offset:a+(hi&65535)*2**32,size:b+(hi>>>16)*2**32});
  else for(let i=0;i<b;i++) visit(a+i,rel);
}
visit(0,'');
assert(files.some(f=>f.rel.toLowerCase()==='default.xex'),'Expected default.xex at archive root');
assert(files.reduce((s,f)=>s+f.size,0)<10*1024**3,'Unexpected archive size');
const root=fs.mkdtempSync(path.resolve('.extract-'));
for(const file of files.sort((a,b)=>a.offset-b.offset)){
  const dest = path.join(root,file.rel);
  fs.mkdirSync(path.dirname(dest),{recursive:true});
  const out = fs.openSync(dest,'wx');
  const end=file.offset+file.size;
  for(let pos=file.offset;pos<end;) {
    const i=Math.floor(pos/65536), skip=pos%65536;
    assert(starts[i]+sizes[i] <= u64(footer,8));
    const raw=read(starts[i],sizes[i]);
    const data=raw.length===65536 ? raw : zstdDecompressSync(raw,{maxOutputLength:65536});
    const chunk=data.subarray(skip,skip+end-pos);
    assert(chunk.length>0);
    assert.equal(fs.writeSync(out,chunk),chunk.length);
    pos+=chunk.length;
  }
  fs.closeSync(out);

}
fs.closeSync(fd);
validate(root);
fs.renameSync(root,'assets');
console.log('Extracted',files.length,'files to assets.');
