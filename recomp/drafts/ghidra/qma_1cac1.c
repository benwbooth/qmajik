/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_0f01 at 2bbc:0f01
 * Census entries: 23CC:0F01
 */


undefined2 __cdecl16far FUN_2bbc_0f01(undefined4 param_1)

{
  int iVar1;
  int in_DX;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int local_6;
  int local_4;
  
  uVar4 = 0x4fe3;
  iVar3 = (int)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar2 + 8),*(undefined2 *)(iVar2 + 10),0x59,0x4fe3);
  if ((0x27 < *(int *)(iVar1 + 0x12)) && (*(int *)(iVar1 + 0x12) < 0x1c3)) {
    local_6 = FUN_141d_2648(*(undefined2 *)(iVar2 + 8),*(undefined2 *)(iVar2 + 10),0x81,uVar4);
    iVar1 = DAT_5057_0145;
    local_4 = in_DX;
    if (((DAT_5057_0145 == iVar3) &&
        (((local_4 = in_DX, DAT_5057_0143 == iVar2 && (local_4 = in_DX, local_6 != 0 || in_DX != 0))
         && (local_4 = in_DX, DAT_5057_0145 == iVar3)))) &&
       (local_4 = in_DX, DAT_5057_0143 == iVar2)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x19a,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
    while (local_6 != 0 || local_4 != 0) {
      FUN_141d_2a22(iVar2,iVar3,local_6,local_4);
      local_6 = FUN_141d_2648(*(undefined2 *)(iVar2 + 8),*(undefined2 *)(iVar2 + 10),0x81,uVar4);
      local_4 = iVar1;
    }
  }
  return 0;
}

