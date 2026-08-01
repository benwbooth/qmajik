/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_1c03 at 3bd6:1c03
 * Census entries: 33E6:1C03
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_1c03(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  int iVar1;
  int iVar2;
  
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x246,0x60a4);
  }
  iVar1 = FUN_174e_0573(100,0x4fe3);
  iVar2 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x461,
                        *(undefined1 *)((int)*(undefined4 *)((int)param_1 + 0x14) + 8));
  if (iVar2 < iVar1) {
    FUN_2bbc_0aeb((int)param_1,param_1._2_2_);
  }
  iVar2 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x7e);
  if ((iVar1 != 0 || iVar2 != 0) && (iVar1 = FUN_174e_0573(10), iVar1 < 6)) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x25d,0x60a4);
    }
    iVar1 = DAT_5057_0145;
    iVar2 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)((int)param_1 + 0x2b)
                          ,*(undefined1 *)((int)param_1 + 0x2c));
    if (iVar1 != 0 || iVar2 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x269,0x60a4);
    }
    FUN_141d_2a22((int)param_1,param_1._2_2_,param_2,param_3);
  }
  if ((*(byte *)((int)param_1 + 0x2d) & 4) != 0) {
    FUN_3f51_41f9((int)param_1,param_1._2_2_,1);
  }
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    FUN_2de8_2d71((int)param_1,param_1._2_2_);
  }
  iVar1 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar1;
  return 1;
}

