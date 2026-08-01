/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_0f4d at 4625:0f4d
 * Census entries: 3E35:0F4D
 */


undefined2 __cdecl16far FUN_4625_0f4d(void)

{
  undefined2 uVar1;
  int local_c;
  int local_a;
  int local_8;
  int local_6;
  
  uVar1 = 0x4fe3;
  FUN_1000_1133(&local_c);
  FUN_1000_1f02(DAT_6194_099d,uVar1);
  FUN_1000_13b1(1,DAT_6194_099d);
  FUN_1000_12fd(0,0,1);
  FUN_1000_133e(0,0,local_8 - local_c,local_6 - local_a);
  FUN_1000_1f02(DAT_6194_09a1);
  FUN_1000_13b1(1,DAT_6194_09a1);
  FUN_1000_133e(1,1,(local_8 - local_c) + -1,(local_6 - local_a) + -1);
  if ((DAT_6194_0971 != 0) && (DAT_6194_0971 != 2)) {
    FUN_1000_1f02(DAT_6194_09ad);
    FUN_1000_13b1(1,DAT_6194_09ad);
    FUN_1000_133e(2,2,(local_8 - local_c) + -2,(local_6 - local_a) + -2);
    FUN_1000_133e(3,3,(local_8 - local_c) + -3,(local_6 - local_a) + -3);
    FUN_1000_1f02(DAT_6194_099b);
    FUN_1000_13b1(1,DAT_6194_099b);
    FUN_1000_133e(4,4,(local_8 - local_c) + -4,(local_6 - local_a) + -4);
    FUN_1000_133e(5,5,(local_8 - local_c) + -5,(local_6 - local_a) + -5);
  }
  return 0;
}

