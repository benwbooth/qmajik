/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_094e at 174e:094e
 * Census entries: 0F5E:094E
 */


undefined2 __cdecl16far FUN_174e_094e(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  iVar2 = (int)DAT_5057_0108;
  iVar1 = *(int *)(iVar2 + (param_1 + 1) * 400 + param_2 * 8 + 6);
  if ((((iVar1 == 3) || (iVar1 == 8)) &&
      ((iVar1 = *(int *)(iVar2 + (param_1 + -1) * 400 + param_2 * 8 + 6), iVar1 == 3 || (iVar1 == 8)
       ))) || (((iVar1 = *(int *)(iVar2 + param_1 * 400 + (param_2 + 1) * 8 + 6), iVar1 == 3 ||
                (iVar1 == 8)) &&
               ((iVar1 = *(int *)(iVar2 + param_1 * 400 + (param_2 + -1) * 8 + 6), iVar1 == 3 ||
                (iVar1 == 8)))))) {
    uVar3 = 1;
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}

