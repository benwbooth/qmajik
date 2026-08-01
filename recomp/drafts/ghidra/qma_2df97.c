/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2237 at 3bd6:2237
 * Census entries: 33E6:2237
 */


int __cdecl16far FUN_3bd6_2237(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  iVar3 = (int)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  iVar1 = FUN_3bd6_2296(iVar2,iVar3,0x418,*(undefined1 *)((int)*(undefined4 *)(iVar2 + 0x14) + 0x19)
                        ,0x4fe3);
  if (((DAT_5057_0145 == iVar3) && (DAT_5057_0143 == iVar2)) && (iVar1 < 2)) {
    iVar1 = 2;
  }
  else if (iVar1 < 1) {
    iVar1 = 1;
  }
  return iVar1;
}

