/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0c17 at 44f9:0c17
 * Census entries: 3D09:0C17
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_44f9_0c17(void)

{
  undefined4 uVar1;
  int iVar2;
  undefined2 uVar3;
  int local_6;
  int local_4;
  
  uVar3 = 0x4fe3;
  local_4 = (int)((ulong)_DAT_616d_01a8 >> 0x10);
  iVar2 = 1;
  DAT_616d_020e = 0;
  DAT_616d_020c = 0;
  DAT_616d_01a6 = 0;
  DAT_616d_01a4 = 0;
  local_6 = (int)_DAT_616d_01a8;
  while (local_6 != 0 || local_4 != 0) {
    FUN_44f9_11a4(0x13f,(char *)s_broad_sword_50ae_43a2 + 5,local_6,local_4,uVar3);
    FUN_1af5_107b(local_6,local_4);
    FUN_44f9_1146(0x20c,0x616d,local_6,local_4);
    FUN_44f9_0764(0x131,(char *)s_broad_sword_50ae_43a2 + 5,0x1a4,0x616d,local_6,local_4);
    uVar1 = *(undefined4 *)(iVar2 * 4 + 0x1a8);
    local_4 = (int)((ulong)uVar1 >> 0x10);
    iVar2 = iVar2 + 1;
    local_6 = (int)uVar1;
  }
  return 0;
}

