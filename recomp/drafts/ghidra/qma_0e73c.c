/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_172c at 1d01:172c
 * Census entries: 1511:172C
 */


undefined2 __cdecl16far
FUN_1d01_172c(undefined2 param_1,int param_2,undefined2 param_3,undefined2 param_4)

{
  int iVar1;
  undefined2 uVar2;
  int iVar3;
  int in_DX;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  if (8 < param_2) {
    param_2 = 1;
  }
  iVar4 = 0;
  do {
    if (param_2 <= iVar4) {
      return 0;
    }
    do {
      iVar1 = FUN_174e_0573(8,uVar5);
      iVar1 = iVar1 + -1;
      if (iVar1 < 5) break;
    } while (iVar1 != 7);
    uVar2 = FUN_1d01_129b(iVar1);
    iVar3 = FUN_174e_0573(uVar2,uVar5);
    iVar1 = FUN_1d01_17b6(iVar1,iVar3 + -1,0xffff,param_1,0xffff,0xffff);
    if (iVar1 == 0 && in_DX == 0) {
      iVar4 = iVar4 + -1;
    }
    else {
      FUN_1af5_1e4d(param_3,param_4,iVar1,in_DX);
    }
    iVar4 = iVar4 + 1;
  } while( true );
}

