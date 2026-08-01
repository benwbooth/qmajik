/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_26a6 at 3bd6:26a6
 * Census entries: 33E6:26A6
 */


undefined2 __cdecl16far FUN_3bd6_26a6(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  
  FUN_4625_1249(2,0x4fe3);
  FUN_141d_32ee((int)param_2,param_2._2_2_,0x405);
  FUN_141d_32ee((int)param_1,param_1._2_2_,0x402);
  if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x275,0x60a4);
  }
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x2aa,0x60a4);
  }
  if ((((*(int *)((int)param_1 + 0xc) == 0 && *(int *)((int)param_1 + 0xe) == 0) ||
       (*(int *)((int)param_2 + 0xc) == 0 && *(int *)((int)param_2 + 0xe) == 0)) &&
      ((((*(int *)((int)param_1 + 0xc) != 0 || *(int *)((int)param_1 + 0xe) != 0 ||
         (*(int *)((int)param_2 + 0xc) != 0 || *(int *)((int)param_2 + 0xe) != 0)) ||
        ((DAT_5057_0145 == param_2._2_2_ && (DAT_5057_0143 == (int)param_2)))) ||
       ((DAT_5057_0145 == param_1._2_2_ && (DAT_5057_0143 == (int)param_1)))))) &&
     (((*(int *)((int)param_1 + 0xc) == 0 && *(int *)((int)param_1 + 0xe) == 0 ||
       (DAT_5057_0145 != param_2._2_2_)) || (DAT_5057_0143 != (int)param_2)))) {
    iVar3 = DAT_5057_0145;
    iVar2 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0xb);
    if (iVar3 != 0 || iVar2 != 0) {
      iVar3 = FUN_174e_0573(0x32);
      if (iVar3 < 0x23) {
        iVar3 = FUN_174e_0573(*(byte *)((int)param_1 + 0x2a) / 0x32 << 3);
        piVar1 = (int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x10);
        *piVar1 = *piVar1 - iVar3;
        if (*(int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x10) < 0) {
          FUN_1f48_1a4b((int)param_2,param_2._2_2_);
        }
      }
      iVar3 = FUN_174e_0573(0x32);
      if (iVar3 < 0x13) {
        iVar3 = FUN_174e_0573(*(byte *)((int)param_2 + 0x2a) / 0x32 << 2);
        piVar1 = (int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10);
        *piVar1 = *piVar1 - iVar3;
        if (*(int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10) < 0) {
          FUN_1f48_1a4b((int)param_1,param_1._2_2_);
        }
      }
    }
    if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
      FUN_4874_0143((int)param_2,param_2._2_2_);
    }
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      FUN_4874_0143((int)param_1,param_1._2_2_);
    }
  }
  return 0;
}

