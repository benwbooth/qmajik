/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0533 at 31b3:0533
 * Census entries: 29C3:0533
 */


undefined2 __cdecl16far FUN_31b3_0533(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  undefined2 uVar1;
  undefined2 in_DX;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  uVar1 = FUN_1d01_17b6(9,2,0,1,0xffff,0xffff,0x4fe3);
  FUN_1af5_1e4d(param_2,param_3,uVar1,in_DX,uVar2,uVar1,in_DX);
  if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
    *(int *)((int)param_1 + 0x12) = *(int *)((int)param_1 + 0x12) * 10;
  }
  FUN_31b3_1f23(uVar1,in_DX,(int)param_1,param_1._2_2_);
  if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
    *(int *)((int)param_1 + 0x12) = *(int *)((int)param_1 + 0x12) / 10;
  }
  return 1;
}

