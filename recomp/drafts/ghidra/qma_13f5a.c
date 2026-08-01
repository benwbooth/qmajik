/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_17aa at 227b:17aa
 * Census entries: 1A8B:17AA
 */


undefined2 __cdecl16far FUN_227b_17aa(undefined4 param_1,uint *param_2,uint *param_3)

{
  undefined2 uVar1;
  
  if (((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) &&
     ((*(int *)((int)param_1 + 0xc) == 0 && *(int *)((int)param_1 + 0xe) == 0 ||
      ((*(byte *)((int)param_1 + 0x2d) & 4) == 0)))) {
    if (*(int *)((int)param_1 + 0x10) != 0 || *(int *)((int)param_1 + 0x12) != 0) {
      *param_2 = (uint)*(byte *)((int)*(undefined4 *)((int)param_1 + 0x10) + 0x2b);
      *param_3 = (uint)*(byte *)((int)*(undefined4 *)((int)param_1 + 0x10) + 0x2c);
      return 1;
    }
    *param_2 = (uint)*(byte *)((int)param_1 + 0x2b);
    *param_3 = (uint)*(byte *)((int)param_1 + 0x2c);
    return 0;
  }
  uVar1 = FUN_2bbc_048e(0x227b,(int)param_1,param_1._2_2_,(uint *)param_2,param_2._2_2_,
                        (uint *)param_3,param_3._2_2_,0x4fe3);
  return uVar1;
}

