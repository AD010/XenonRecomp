# Hulk original PC restoration: isolated CPU reference

XenonRecomp --hulk-function config.toml 0xADDRESS output.cpp

The command uses the existing XEX analysis and emits one exact function entry only, rejecting unknown/conflicting extents and unsupported instruction translation. The output is private PPC-context C++ for comparison, not a standalone x86 ABI implementation and not a hook. Use the existing verified Hulk USA function addresses and a private config; the output must not be committed or shipped. Existing normal CLI unchanged. Full build and real XEX execution of this command are not verified yet.
