/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0366 at 354c:0366
 * Census entries: 2D5C:0366
 */


void FUN_354c_0366(undefined2 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  
  iVar2 = DAT_5057_0135._2_2_;
  iVar1 = (int)DAT_5057_0135;
  if ((int)param_2 == 0 && param_2._2_2_ == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x58,0x5f81,0x4fe3);
  }
  if ((DAT_5057_0135._2_2_ == param_2._2_2_) && ((int)DAT_5057_0135 == (int)param_2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(99,0x5f81,0x4fe3);
  }
  if (*(int *)((int)param_2 + 0xc) != 0 || *(int *)((int)param_2 + 0xe) != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x7b,0x5f81,0x4fe3);
  }
  if ((*(byte *)((int)param_2 + 0x30) & 2) != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x91,0x5f81,0x4fe3);
  }
  *(int *)((int)param_2 + 0xe) = DAT_5057_0135._2_2_;
  *(int *)((int)param_2 + 0xc) = iVar1;
  *(undefined2 *)((int)param_2 + 0x12) = 0;
  *(undefined2 *)((int)param_2 + 0x10) = 0;
  if ((iVar2 == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0xad,0x5f81,0x4fe3);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0xb9,0x5f81,0x4fe3);
}

