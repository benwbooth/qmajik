/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2ccb at 1f48:2ccb
 * Census entries: 1758:2CCB
 */


undefined2 __cdecl16far FUN_1f48_2ccb(undefined2 param_1,undefined2 param_2)

{
  bool bVar1;
  bool bVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  int in_DX;
  int iVar5;
  undefined2 uVar6;
  undefined4 local_6;
  
  if (DAT_5057_0120 < 2) {
    iVar5 = 10;
  }
  else {
    iVar5 = DAT_5057_0120 + 10;
    if (0x1e < iVar5) {
      iVar5 = 0x1e;
    }
  }
  puVar4 = (undefined4 *)FUN_1f48_0c1d(0,0x11,0,iVar5,0x4fe3);
  local_6 = (undefined4 *)CONCAT22(in_DX,puVar4);
  if (puVar4 != (undefined4 *)0x0 || in_DX != 0) {
    FUN_3f51_41f9(puVar4,in_DX,1);
    *(int *)(puVar4 + 9) = DAT_5057_011e + 10;
    FUN_1af5_1f73(param_1,param_2,puVar4,in_DX);
    puVar3 = (undefined4 *)DAT_5057_013f;
    *(int *)((int)puVar4 + 2) = DAT_5057_013f._2_2_;
    *(undefined4 **)local_6 = puVar3;
    bVar1 = (undefined4 *)DAT_5057_013f != (undefined4 *)0x0;
    bVar2 = DAT_5057_013f._2_2_ != 0;
    DAT_5057_013f._0_2_ = puVar4;
    DAT_5057_013f._2_2_ = in_DX;
    if (bVar1 || bVar2) {
      uVar6 = (undefined2)((ulong)*local_6 >> 0x10);
      iVar5 = (int)*local_6;
      *(int *)(iVar5 + 6) = in_DX;
      *(undefined2 *)(iVar5 + 4) = puVar4;
    }
  }
  return 0;
}

