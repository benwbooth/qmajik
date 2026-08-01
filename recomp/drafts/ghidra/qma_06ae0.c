/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2910 at 141d:2910
 * Census entries: 0C2D:2910
 */


undefined2 __cdecl16far FUN_141d_2910(int *param_1)

{
  int iVar1;
  undefined2 uVar2;
  
  if ((int *)param_1 != (int *)0x0 || param_1._2_2_ != 0) {
    ((int *)param_1)[8] = 0;
    ((int *)param_1)[7] = 0;
    ((int *)param_1)[10] = 0;
    ((int *)param_1)[9] = 0;
    ((int *)param_1)[0xc] = 0;
    ((int *)param_1)[0xb] = 0;
    ((int *)param_1)[1] = DAT_5057_0125;
    *param_1 = (int)DAT_5057_0123;
    ((int *)param_1)[3] = 0;
    ((int *)param_1)[2] = 0;
    if (*param_1 != 0 || ((int *)param_1)[1] != 0) {
      uVar2 = (undefined2)((ulong)*(undefined4 *)param_1 >> 0x10);
      iVar1 = (int)*(undefined4 *)param_1;
      *(int *)(iVar1 + 6) = param_1._2_2_;
      *(undefined2 *)(iVar1 + 4) = (int *)param_1;
    }
    DAT_5057_00fe = DAT_5057_00fe + 1;
    DAT_5057_0123 = (int *)param_1;
    DAT_5057_0125 = param_1._2_2_;
  }
  return 0;
}

