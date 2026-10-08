# Fast-travel crash investigation

Evidence: ReadableSkyrim 0.2.15, Skyrim 1.7.104; captures from processes 13080 and 22716 on 2026-10-03. Preserved locally in dist/crash-dumps/0.2.15 with the matching old DLL and log.

Both exception contexts have RIP SkyrimSE+0xd14736, `mov rax,[rcx]`, RCX=0. The caller at SkyrimSE+0xcf3966 calls it immediately after a conversion/resolution operation returned null. This is inside the native member visitor's conversion step, before calling our visitor. Both stacks include:

```
SkyrimSE+0xd14736
SkyrimSE+0xcf396b
SkyrimSE+0xcf8aed
SkyrimSE+0xd14a1d
SkyrimSE+0xd3a043
SkyrimSE+0xcf8d20
ReadableSkyrim+0x361c1   GFxValue::VisitMembers wrapper
ReadableSkyrim+0x2a5c8  ResizeWidgets standalone-button enumeration
ReadableSkyrim+0x1817f  Walk after calling ResizeWidgets
ReadableSkyrim+0x18357  Walk recursion
ReadableSkyrim+0x18357  Walk recursion
ReadableSkyrim+0x168d6  ResizeTimer::Call
```

The old Release build had no PDB; function locations were identified from the call sequence and adjacent string references in disassembly. The exact failing member name and owning movie are not present in these small dumps. A stale MovieClip reference is the working explanation, not a directly observed member identity. Fast-travel interactions are the consistent reproduction.

0.2.16 removes all generic enumeration from the map path, including the button-marking helper. It retains exception capture and adds Release PDB output. Unit tests exercise the targeted traversal but cannot reproduce the native Scaleform crash. User validation is still required. If it recurs, use the new matching PDB and dump rather than claiming the cause is resolved.
