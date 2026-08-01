/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_29e4 at 141d:29e4
 * Census entries: 0C2D:29E4
 */


undefined2 __cdecl16far FUN_141d_29e4(void)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  
  for (iVar2 = 0; iVar2 < 100; iVar2 = iVar2 + 1) {
    for (iVar3 = 0; iVar3 < 0x32; iVar3 = iVar3 + 1) {
      pbVar1 = (byte *)((int)DAT_5057_013b + iVar2 * 100 + iVar3 * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
    }
  }
  return 0;
}

