/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0b26 at 354c:0b26
 * Census entries: 2D5C:0B26
 */


undefined2 __cdecl16far FUN_354c_0b26(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 uVar2;
  int in_DX;
  int iVar3;
  uint uVar4;
  uint uVar5;
  undefined2 uVar6;
  
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0x89,0x4fe3);
  if (in_DX != 0 || iVar1 != 0) {
    uVar6 = FUN_3844_06c1(iVar3,uVar6,(int)param_2,param_2._2_2_);
    return uVar6;
  }
  if ((int)(((uint)*(byte *)(iVar3 + 0x2b) -
            (uint)*(byte *)((int)*(undefined4 *)(iVar3 + 0xc) + 0x2b)) *
            ((uint)*(byte *)(iVar3 + 0x2b) -
            (uint)*(byte *)((int)*(undefined4 *)(iVar3 + 0xc) + 0x2b)) +
           ((uint)*(byte *)(iVar3 + 0x2c) -
           (uint)*(byte *)((int)*(undefined4 *)(iVar3 + 0xc) + 0x2c)) *
           ((uint)*(byte *)(iVar3 + 0x2c) -
           (uint)*(byte *)((int)*(undefined4 *)(iVar3 + 0xc) + 0x2c))) < 0xe2) {
    if ((*(int *)(iVar3 + 0x10) != 0 || *(int *)(iVar3 + 0x12) != 0) &&
       ((*(byte *)((int)*(undefined4 *)(iVar3 + 0x10) + 0x2d) & 0x80) != 0)) {
      *(undefined2 *)(iVar3 + 0x12) = 0;
      *(undefined2 *)(iVar3 + 0x10) = 0;
    }
    if (*(int *)(iVar3 + 0x10) == 0 && *(int *)(iVar3 + 0x12) == 0) {
      if ((*(int *)((int)param_2 + 0x12) == 0) || ((*(byte *)(iVar3 + 0x2d) & 1) == 0)) {
        FUN_3844_0008(iVar3,uVar6);
        return 1;
      }
      uVar4 = *(uint *)((int)param_2 + 0x12) & 0xff;
      uVar5 = *(int *)((int)param_2 + 0x12) >> 8;
      uVar2 = FUN_141d_097d(uVar4 - *(byte *)(iVar3 + 0x2b),uVar5 - *(byte *)(iVar3 + 0x2c));
      FUN_3844_0cde(iVar3,uVar6,uVar2);
      if (*(byte *)(iVar3 + 0x2b) != uVar4) {
        return 1;
      }
      if (*(byte *)(iVar3 + 0x2c) != uVar5) {
        return 1;
      }
      *(undefined2 *)((int)param_2 + 0x12) = 0;
      return 1;
    }
    *(undefined2 *)((int)param_2 + 10) = 0x94;
    *(undefined2 *)((int)param_2 + 0x12) = 2;
  }
  else {
    FUN_354c_0624(iVar3,uVar6,(int)param_2,param_2._2_2_);
  }
  *(int *)(iVar3 + 0x24) = *(int *)(iVar3 + 0x24) + 1;
  return 1;
}

