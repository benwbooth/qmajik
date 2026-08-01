/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_3114 at 141d:3114
 * Census entries: 0C2D:3114
 */


uint __cdecl16far FUN_141d_3114(void)

{
  uint uVar1;
  uint uVar2;
  
  uVar1 = FUN_4fde_000f(0,0x4fe3);
  uVar2 = uVar1 & 0xff;
  if (uVar2 == 0) {
    uVar2 = (uVar1 >> 8) + 0x100;
  }
  return uVar2;
}

