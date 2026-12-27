# Known issues and test coverage

Use the [issue tracker](https://github.com/Hydelix/FNC-Recomp/issues) for updates. Include the commit, hardware, renderer, game mode, exact steps and a short redacted log excerpt. Keep proprietary data and memory dumps local.

## Investigate matching gloves and reflective trunks

Observed in offline Fight Now with Tyson vs. Ali at Boardwalk Hall. Both boxers had dark gloves and nearly identical reflective trunks. Check material textures, shader constants and resolve paths. The log also reports missing player_simple_shadows_gp_alpha.fxo and player_ringgirl_dark_gp.fxo. Their relevance is unknown. Compare outfits across venues and confirm accurate colors without regressing the camera or lighting.

## Verify local lead profile creation and save persistence

Startup warns that saving and loading require a lead profile. The offline Player identity alone did not remove this warning. Test My Corner profile management, storage selection, saving and loading after a full restart with disposable data. Check the XAM user, content and storage implementations. Do not rely on career saves yet.

## Test Champion Mode, Legacy Mode and extended matches

Only short offline Fight Now sessions were exercised, including a knockdown and count-out. Test round transitions, full bouts, rematches, replays, training, career modes and local multiplayer. Record the first failing screen and any unimplemented imports actually called. Watch memory usage across repeated bouts. The previous event-pool exhaustion was patched and has a standalone regression test.

## Verify XMA audio and XAudio2 layout for XDK 11626

The host initialized stereo at 48 kHz. Commentary, effects, music playback and synchronization have not been verified. Check XAudio2_StateNoFlags, XAudio2_VoiceDetailsChannels and XAudio2_VoiceDetailsRate in config/game.toml against this revision. Exercise both streaming input buffers and check for silence, underruns and drift.

## Validate controllers and keyboard coverage

Keyboard navigation and punches worked. An Xbox 360 controller was detected but physical input, rumble, reconnects and second-player controls remain untested. Test analog punches, blocking and knockdown recovery. Keyboard sticks and triggers are digital and prompts use Xbox labels.

## Measure frame pacing and renderer compatibility

At 1280 × 720 on an i5-9400F, 16 GB DDR4 and RX 580 2048SP 8 GB, observed gameplay was around 30 FPS with a dip to 25.5 and larger menu dips. The F10 ceiling does not guarantee 60 FPS. Measure frame times with warm and cold shader caches. Check higher resolutions and Vulkan separately. The texture readback fix targets D3D12 only.

## Audit unsupported Xbox services and offline startup

Xbox Live and EA online features are unavailable. Cancel the name prompt with Esc and acknowledge the warning with K. The optional Xbox camera reports disconnected. Some Xbox kernel and XAM imports lack implementations. Document which are actually exercised, prioritize offline functionality and check the startup worker retry in src/game/hooks.cpp.

## Validate additional dumps and clean build environments

Only one default.xex hash is supported. The SDK scanner used an inferred layout from XDK 20135 with manual corrections for 11626. Other releases and title updates require separate validation. The .zar reader supports the tested v1 layout and simple filenames. Test additional lawful dumps locally, dependency availability on fresh Windows installs and interrupted extraction. Never attach game data.

## Regression checks

Test the portable ZIP separately from the source checkout. Put a single ZArchive v1 dump in assets, confirm that extraction finishes in assets/extracted, and relaunch without the archive. Check that a direct assets/default.xex takes priority. Malformed archives, multiple archives and incomplete extracted folders should give actionable errors without replacing files. The first launch requires room for both the original archive and the extracted game.

The current fixes cover shader uploads and device calls, the startup worker, optional camera handling, network events, XMA buffers, D3D12 readback, kernel object lifetime and packed normals. Run tests\run.cmd and repeat Tyson vs. Ali at Boardwalk Hall after runtime changes. Check that the ring and fighters appear, the camera moves, punches respond and the match continues past the first 30 seconds.
