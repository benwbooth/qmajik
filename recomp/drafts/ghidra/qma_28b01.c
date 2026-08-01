/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_06c1 at 3844:06c1
 * Census entries: 3054:06C1
 */


undefined2 __cdecl16far FUN_3844_06c1(undefined2 param_1,undefined2 param_2)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  iVar1 = FUN_174e_0573(10,0x4fe3);
  if (iVar1 < 6) {
    uVar2 = 0;
  }
  else {
    do {
      iVar1 = FUN_174e_0573(9,uVar2);
    } while (iVar1 == 5);
    uVar2 = FUN_3844_0cde(param_1,param_2,iVar1);
  }
  return uVar2;
}

