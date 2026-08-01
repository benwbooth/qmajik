/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_1753 at 141d:1753
 * Census entries: 0C2D:1753
 */


int __cdecl16far FUN_141d_1753(int param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  iVar3 = 0;
  if (param_3 != 0) {
    for (iVar2 = 0; iVar2 < param_2; iVar2 = iVar2 + 1) {
      iVar1 = FUN_174e_0573(param_3,uVar4);
      iVar3 = iVar3 + iVar1;
    }
    param_1 = param_1 + iVar3;
  }
  return param_1;
}

