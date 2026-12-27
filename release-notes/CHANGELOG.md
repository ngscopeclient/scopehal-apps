# ngscopeclient change log

This is a running list of significant bug fixes and new features since the last release, which will eventually be merged into release notes for the next version.

## New features since v0.3

* Drivers: Initial R&S RTP support
* Drivers: Improved stability of Keysight Infiniium driver
* Drivers: Initial LibreVNA driver, only supports use as a signal generator not VNA mode yet (https://github.com/ngscopeclient/scopehal/pull/1133)
* Filters: Initial version of DAC8552 SPI decoder (https://github.com/ngscopeclient/scopehal/pull/1106, https://github.com/ngscopeclient/scopehal-docs/pull/124)
* Filters: Initial version of 1000base-X raw driver (decodes 1000base-X PCS without Ethernet framing for strange proprietary devices)
* Filters: basic math filters (add, subtract, multiply, divide) now warn if doing vector-vector operations with different timebase (https://github.com/ngscopeclient/scopehal/issues/1090, https://github.com/ngscopeclient/scopehal-apps/issues/1042)
* Filters: vector magnitude and phase filters allow scalar as well as vector values (https://github.com/ngscopeclient/scopehal/pull/1131)
* Filters: Scalar stairstep filter has options to stop on completion, and do either log or linear steps (https://github.com/ngscopeclient/scopehal/pull/1134)
* Filters: SPI now supports less-common CPHA/CPOL modes (https://github.com/ngscopeclient/scopehal/issues/172, https://github.com/ngscopeclient/scopehal/pull/1128)
* GUI: grid auto scaling now handles very small values (e.g. nA) better

## Breaking changes since v0.3

We try to maintain compatibility with older versions of ngscopeclient but occasionally we have no choice to change the interface of a block in a way that requires old filter graphs to be updated.

NOTE: This section only lists changes which are potentially breaking to an *end user*. Prior to the version 1.0 release, there is no expectation of API/ABI stability and internal software interfaces may change at any time with no warning.

None yet

## Bugs fixed since v0.3

* Core: Fixed bug where very small current values would pretty-print as mA when inappropriate (e.g. 0.001 mA instead of 1 uA)
* Core: ensure scratch buffers are freed before shutting down Vulkan (fixes potential crash during exit)
* Core: FlowGraphNode::DetachInputs would crash if some inputs were null and others were not
* Drivers: Fixed crash in DSLabs driver (https://github.com/ngscopeclient/scopehal/pull/1130)
* Drivers: PicoScope driver did not cache sample rate and memory depths
* Drivers: ThunderScope now checks sequence numbers after single-shot trigger to prevent stale data being left in buffer
* Drivers: Fixed several issues related to triggering and memory depth control in Keysight Infiniium driver
* Drivers: Fixed several initialization bugs in R&S RTP driver
* Filters: Deskew filter always outputted a volts-vs-fs waveform even if the input had different units (https://github.com/ngscopeclient/scopehal/pull/1132)
* Filters: PRBS decode gave occasional incorrect outputs with very short inputs
* Filters: sin(x)/x upsampling filter phase shifted the input by the width of the sinc kernel
* GUI: fixed bug where function generator channels didn't draw as collapsible tree nodes
* GUI: error/warning message display in filter graph would be truncated without scrolling or wrapping if it was too long
* GUI: channel properties dialog allowed setting a channel's attenuation to zero which gave nonsensical results (https://github.com/ngscopeclient/scopehal-apps/issues/1039)

## Other changes since v0.3

* CI: Added several new hardware-in-loop tests for ThunderScope + FPGA board running filters on real waveforms
* CI: aarch64 Debian runner now uses virtio-venus rather than llvmpipe
* CI: Use local git mirror rather than hammering github every build
* Core: Now build with C++ 20 on all platforms. It's almost 2027, even the oldest platforms we support should have a C++ 20 compiler by now

## Known issues

* Deletion of a filter by pressing "delete" with the node selected in the filter graph editor is not always possible, since not all possible consumers are tracked in the filter graph yet. If you try to delete a block and it doesn't go away, stdout and the log viewer dialog should show a message about X unresolved dangling references; you will need to find and close these windows manually. Export-to-file filters have a known reference leak and are currently impossible to delete once added to a session.
