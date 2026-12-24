# Change Log

## [1.3.x]

### Added
- CLAP plugins now appear in the Unverified plugin menu and can be added to a graph without a prior scan.
- Graph Mixer: channel strips can be hidden via right-click and restored from the mixer background's right-click menu.
- Script node DSP and UI scripts can be opened from the node's right-click menu in the graph editor and from a Script button in the Node panel.
- Root graphs can be re-ordered in the session tree by drag and drop, or with Move Up and Move Down in the right-click menu.
- The session tree's expanded/collapsed state is saved with the session and restored when it is reopened.
- Multithreaded rendering: root graphs can be rendered across multiple cores. Off by default; enable it from the Experimental section in Preferences.
- Crash logging: an uncaught exception or fatal signal on any thread now writes the error and a backtrace to `main.log` before the application exits.
- Safe start: if Element died while opening the last session, the next launch asks whether to open it anyway or start with an empty session instead of failing again.
- Session autosave: a recovery copy of an unsaved session is written every two minutes next to the session file (`<name>.els.recover`) and offered on the next launch if it is newer than the saved file. It is removed on save or close.
- Lua console: `View > Console` has a default shortcut (F3); the console keeps its variables and command history when closed and reopened; results and `console.log` print to the console; `session()` returns the live session.
- MIDI mapping of the transport buttons: Play, Stop, Record and Seek Start can be learned like tap tempo (map mode + click the button, or right-click the button), from a note or a CC edge, and are listed and editable in the MIDI Mappings panel.

### Changed
- Disconnected audio devices are no longer silently replaced with another device: Element closes the device, shows its status in the status bar, and automatically restores it when it reconnects. Double-click the status label to open audio settings.
- Graph Mixer: larger fonts for node names, dB readouts and the meter scale, plus a higher-contrast layout.
- Graph Mixer: channel strip name headers now use the node's block color from the graph editor.
- Double-clicking a channel strip fader resets it to 0 dB.
- Selected nodes now show the same accent outline in both the graph editor and the Graph Mixer.
- Note names throughout the UI now use scientific pitch notation (middle C = C4), matching the convention used by most DAWs.
- Node context menu (graph editor, connection grid, plugin window) rebuilt on JUCE menu actions; item actions now run asynchronously, which avoids crashes when an action replaces the view that showed the menu.
- Script node: DSP scripts are validated before they are applied by running a few cycles in a scratch state; scripts that raise or produce non-finite audio are rejected with the error shown in the script editor and logged to the console.
- Lua: `el.command` works again through `Context:commands()`; the unused `scripts/commands.lua` and dead scripting-engine members were removed.

### Fixed
- Freeze on Windows when an ASIO audio interface is disconnected. Reconnection is now driven by system hardware notifications instead of repeatedly probing the driver.
- Blocks embedded in the graph return to their embedded state when the plugin window is closed.
- MIDI Monitor note names displayed two octaves too high.
- MIDI Monitor logged Start/Stop/Continue messages twice.
- CLAP: plugin UIs displaying incorrectly on Linux.
- Windows: the file watcher spun at 100% CPU and could prevent a clean shutdown when unhandled file change notifications were delivered (e.g. by OneDrive).
- A Lua error inside a Script node's `process` function terminated the application with no crash report. Errors now disable that script and are reported instead.
- Enabled MIDI inputs and the default MIDI output were lost from settings across restarts, breaking external MIDI clock sync (#1181). MIDI settings are now saved when they change, remembered inputs whose device is unplugged are kept, and the plugin scanner and secondary instances no longer rewrite settings.
- Lua console: the startup prelude failed silently in development builds, and log messages were appended to the console from the logging thread.
- Linux: plugins bridged through yabridge crashed the plugin scanner, or Element itself when loaded unverified, because Element ignored SIGCHLD process-wide (#1149).
- MIDI Learn ignored the channel of the incoming message, so mappings for the same note or CC on different channels all responded together (#1221). Learned mappings now store the channel; omni can still be selected in the MIDI Mappings panel.

## [1.2.0]

### Added
- Rewritten MIDI mapping engine with a dedicated editing panel, filters, and device/node/parameter display names.
- Tap tempo mapping, including mapping tap tempo via CC.
- Mapping directly to plugin parameters, with persistence and application improvements and a blink indicator when engaged by MIDI.
- Node panel listing of MIDI Programs, with in-place program number editing and selection kept in sync when the program changes externally.
- Plugin favorites and visibility options.
- Per-program time signature support in the MIDI Set List.
- Read/write access to the session tempo from Lua scripts.
- UI feedback and heartbeat-based progress checks for large shell plugin scans.
- Registration of custom panels with the navigation panel.

### Changed
- Tighten symbol visibility globally via CMake to avoid crashing plugins that don't hide their own symbol visibility and are also built with JUCE.
- Improve meter accuracy: stabilize the RMS time window in node processing and apply calibration dB so a -20dB test tone reads -20dB.
- Purge old mapping data once migrated to the new mapping format.
- Decouple mapping actions out of the device service and into a dedicated mapping service.
- Use a consistent grey for table/list/tree highlight colors.
- Clean up public API headers and fix typos.
- Update minimum supported OS in the README.

### Fixed
- Scanner: better handling of plugin crashes, avoiding blacklisting of otherwise good scans.
- CLAP: use default plugin paths correctly on first run.
- CLAP: store the CLAP transport on the processor type; avoid a thread warning when deactivating.
- Silence a `-Wstringop-overflow` warning in `AudioEngine::prepareToPlay`.
- Subgraphs no longer have their name overwritten when loading.
- Expose the pre-JUCE-8.0.13 public `AudioProcessor::createEditor` so internal audio processor types can still instantiate multiple UIs.

## [1.1.1]

### Added
- Value, MIDI CC, Tremolo, and Test Tone Script node presets.
- Many additional CLAP host features.
- Performance parameter connectivity to Script node parameters.
- Command to gather offscreen plugin windows back on screen.
- Parse note names into note numbers for a node's key start/end.

### Fixed
- Graph IO node duplication.
- Keep audio out node meters alive and in sync when added from the graph panel.
- Bad URL generation in authorization
- CLAP: Start/Stop handing in host
- CLAP: Some UI's not loading on new macs

## [1.1.0] - 2026-06-29

### Added
- Local authentication option and OAuth sign-in flow with custom URL scheme registration and token exchange.
- Signed appcast URLs including platform information, with expiration check and refresh logic.
- MTC (MIDI Time Code) message generation functions and a Lua script example.
- Insert panel navigation helper.

### Changed
- Update to JUCE 8.0.13.
- Send correct time signature info to the JUCE playhead.
- Fully qualify the juce namespace across header files.
- Switch Windows CI runner to MSVC 2022.
- Disable auth debug logging by default.

### Fixed
- jbridge: correct how audioMaster is passed in JUCE 8.0.13 and improve plugin auto-loading on Windows.
- MIDI velocity curve processing and avoid an unnecessary float round-trip.
- Prevent the audio thread from stuttering when outputting large MIDI messages.
- Preserve the number of ports after loading a project.
- Prevent MIDI out devices from dropping notes on macOS.
- Pitch wheel packing, channel pressure, and clamp return bugs.
- Editor resizing logic in GraphEditorComponent.
- MSVC constexpr mutex constructor in debug builds.

## [1.0.0] - 2026-02-06

### Changed
- Update versioning to include project version in build number.
- Refactor updater interface to use feed URL instead of repository.
- Remove build version suffix for consistency.
- Use JUCE and Sol2 system packages when available.
- Extract sol2 repository based on CMake version.
- Stop using ElementApp.h.
- Reduce binary data size by excluding unused resources.
- Remove alias headers and update client code.
- Improve symbol visibility and export properties for plugin loading.
- Use standard plugin locations on Linux for installation.
- Refactor appcast URL definition for consistency and clarity.

### Added
- Sparkle updater integration for macOS.
- WinSparkle updater support for Windows.
- Background update checks with improved documentation.
- Shutdown handling for updates.
- Update checks prevented on first run.
- Feed URL for updater with availability logging.
- macOS uninstaller target to build Uninstall.app from AppleScript.
- Spoton Scale Chooser program.
- Build and REUSE status badges to README.
- REUSE compliance tagging.

### Removed
- JUCE submodule (now uses system package or FetchContent).
- LVTK submodule and all references to internal LV2/LVTK implementation.
- Unused Element modules and legacy code.
- Obsolete updater documentation.
- Unused strings.cpp file.
- Duplicate includes and unused headers.

### Fixed
- MSVC 14.5+ compilation error in Point.cpp by isolating C linkage from C++ lambda code.
- Ensure IONode's parent graph has minimum port count on setParentGraph.
- Correctly handle parameter sync from plugin to host in CLAP.
- Don't create audio delay ops for control ports on single connection.
- Warnings from JUCE about parameter IDs not being set.
- Hide check updates preference when updater disabled.
- JACK on Windows to use system library loader and symbol lookup functions.
- Linux to correctly acquire exe full path when launched by PATH.
- Remove duplicate include of datapath.hpp in datapathbrowser.hpp.
- Code signing with JUCE CMake helpers.
- Replace hardcoded ASIO SDK path with FetchContent for reproducible builds.

## [1.0.0b2] - 2026-01-06

### Changed
- Update to JUCE 8.0.12.
- Migrate to CMake build system. Meson is no longer used.
- Improve MIDI clock sync algorithm for faster BPM updates.
- Refactor Application class to its own file and allow subclasses to create ContentFactory.
- Update URL macros to use ELEMENT_ prefix for consistency.
- Add option to enable updater support in CMake configuration.

### Added
- CMake build system support with comprehensive configuration options.
- GitHub Actions CI workflows for build, test, and release on Mac/PC/Linux.
- Arch Linux Docker build support and workflow.
- Linux desktop file installation support.
- Unit tests for DelayLockedLoop, MidiClock, AlignedData, AtomicValue, and AtomicLock.
- Comprehensive audio routing unit tests.
- Apply button to IOConfigurationWindow.
- Lua documentation generation with ldoc.
- OSC send utility for testing audio engine.
- Support for ccache to speed up builds.

### Removed
- Qt Installer framework references (deprecated).
- Meson build system files and configurations.
- Unused nodeioconfiguration files.
- Old deploy directory.

### Fixed
- Fix race condition in script reload causing null pointer crash.
- Fix MIDI clock and message collector assertions when audio device not running.
- Fix save prompt on clean project load.
- Convert file choosers to async to prevent crash.
- Fix GCC 15 build error with incomplete type in std::unique_ptr.
- Fix device availability checks in MidiDeviceProcessor.
- Fix AU parameter ID problems.
- Fix compile error when binding lua Point:rotated.
- Fix macOS file system watcher implementation.
- Fix paths on Windows for LV2 plugins.
- Fix problems scanning when crashed plugins file doesn't exist.
- Fix restoration of desktop scale.
- Fix IO node port labels to match containing graph IO.
- CLAP: Fix note off not being handled correctly in synths.
- CLAP: Send time information to plugins.
- LV2: Add port-resize support for Atom output ports.
- eVerb: Use buses layout support instead of old play config method.
- Audio Router Node: Actually size to 12 channels when selected.
- Audio Mixer: Fix crashing when trying to change bus size.
- Audio Mixer: Ensure temp buffer gets sized appropriately before clearing.
- Scanner: Apply default plugin paths on first run.
- Scanner: Use 24 second timeout.
- Generic UI: Show output parameters.

## [1.0.0b1] - 2025-02-04

### Changed
- Migrate to Meson build system.  Projucer no longer needed.
- Migrate to BOOST unit testing.
- Major code refactoring in preparation for future public C++ api and loadable modules.
- Graph Editor - Allow editing graphs that aren't active.
- UI General look and feel improvements.
- Plugin scanner XML now stored in its own file.
- Root graph channel counts are now independent fromt he audio interface.
- Improve multiple selection in graph editor.
- Updated app icon.
- Session, Graph and Node file formats.  Old files can be loaded in 1.0, but 1.0 can't be backported. Session backup is strongly encouraged.
- Internal 'presets' are now called 'nodes.'
- **Breaking** The Script node Lua API has changed. v0.46.x scripts need updated and may not load.

### Added
- Meter bridge view that displays audio interface signal present levels.
- Ability to set a node's color.
- Plugin UI embedding directly in the graph editor.
- Block display modes added: compact and small.
- JACK audio support for Linux, macOS & Windows.
- LV2 plugin support for Linux, macOS & Windows.
- CLAP plugin support for Linux, macOS & Windows.
- jBridge 32bit bridge direct integration (Windows)
- Drag and drop a plugin from the plugin list on placeholder loads it.
- Bulk routing feature in the patch bay.
- Online update features.
- MIDI Set List node with Tempo change.
- Better out-of-process plugin scanning.
- Repo selection built-in with installer.
- Audio File Player - better transport controls.
- Embedded plugin UI display inside graph editor.
- Ability to scan plugins from Element plugins.

### Removed
- Stop using juce BinaryData from old Projucer project. Resources are now generated with Meson.
- **Breaking**: Controller view are hidden by default. MIDI Mapping is to be re-written.
- **Breaking**: Old 'Lua' and 'Script' nodes have been deprecated. Rewrite planned.

### Fixed
- Plugin UIs not filling the plugin window (WAVES and others)
- Plugin UI general display problems.
- Disruptions in audio when enabling Oversampling.
- Zombie process created by the Linux plugin scanner.
- Graph mixer reseting faders to unity gain when selecting.
- Generic parameters not syncing with performance parameters in the plugin version
- Several LV2 problems. Namely CV, patch, and atom support.
- Custom keymappings not retaining state.
- Inverse sustain and Hold buttons in Virtual keyboard.
- Element plugins rendering silence in some hosts.
- Audio File Player: crashing when loading files.
- Broken caps-lock virtual keyboard function.
- Audio Router Node: Mute wasn't working.
- Audio Router Node: disconnecting when reopening saved sessions.
- Broken channel deselection in audio preferences.
- Drag and drop sometimes failing to load plugins.
- MIDI monitor not logging messages after extended use.
- Plugin not reporting latency to the host correctly. Especially during graph editing.
- 7.1 and other bus configurations on third party plugins not saving/restoring with session.
- Broken cubase render in place.
- Problems loading copy protected plugins.
- eVerb state not being applied on state restore.
