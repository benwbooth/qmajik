/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1219 at 3bd6:1219
 * Census entries: 33E6:1219
 */


undefined2 __cdecl16far FUN_3bd6_1219(undefined4 param_1)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  undefined2 uVar7;
  
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  if (*(int *)(iVar4 + 0xc) == 0x80) {
LAB_3bd6_12e3:
    uVar7 = 1;
  }
  else {
    iVar2 = FUN_174e_0573(0x14,0x4fe3);
    if (2 < iVar2) {
      iVar3 = *(int *)(iVar4 + 0x12) - *(int *)(iVar4 + 0x12) / 3;
      *(int *)(iVar4 + 0x12) = iVar3;
      iVar2 = FUN_141d_2648(iVar4,uVar7,0x47);
      if (iVar3 == 0 && iVar2 == 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x189,0x60a4);
      }
      iVar5 = *(int *)(iVar2 + 0x12) >> 8;
      uVar6 = *(uint *)(iVar2 + 0x12) & 0xff;
      if (*(int *)(iVar4 + 0x12) < 5) {
        FUN_1af5_0b78(iVar4,uVar7,iVar5,uVar6);
        FUN_437f_0767(iVar4,uVar7);
        pbVar1 = (byte *)((int)DAT_5057_013b + iVar5 * 100 + uVar6 * 2 + 1);
        *pbVar1 = *pbVar1 | 1;
        goto LAB_3bd6_12e3;
      }
    }
    uVar7 = 0;
  }
  return uVar7;
}

