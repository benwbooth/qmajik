/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_239f at 174e:239f
 * Census entries: 0F5E:239F
 */


undefined2 __cdecl16far FUN_174e_239f(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int in_DX;
  int extraout_DX;
  undefined2 uVar6;
  int local_c;
  int local_a;
  
  iVar1 = FUN_174e_2374(param_1,param_2,0x4fe3);
  if (iVar1 == 0) {
    FUN_174e_061e(0x174e,0xd4,(char *)s_stiletto_50ae_43ed + 2);
    in_DX = extraout_DX;
  }
  FUN_174e_2504(param_1,param_2,0);
  FUN_1f48_2ccb(param_1,param_2);
  iVar1 = FUN_174e_0573(7);
  uVar6 = 0xffff;
  if (iVar1 < 2) {
    iVar1 = 6;
  }
  else if (iVar1 < 3) {
    iVar1 = 5;
  }
  else if (iVar1 < 4) {
    iVar1 = 1;
  }
  else if ((iVar1 < 5) || (iVar1 < 6)) {
    iVar1 = 1;
    uVar6 = 0xe;
  }
  else if (iVar1 < 7) {
    iVar1 = 1;
    uVar6 = 0;
  }
  else if (iVar1 < 8) {
    iVar1 = 1;
    uVar6 = 8;
  }
  for (local_c = 0; local_c < 7; local_c = local_c + 1) {
    iVar2 = FUN_1d01_17b6(iVar1,uVar6,0xffff,DAT_5057_0120,0xffff,0xffff);
    if (iVar2 != 0 || in_DX != 0) {
      *(uint *)(iVar2 + 0x10) = *(uint *)(iVar2 + 0x10) | 4;
      iVar3 = FUN_174e_0573(8);
      iVar4 = FUN_174e_0573(6);
      iVar4 = (param_2 + 3) - iVar4;
      while( true ) {
        local_a = (4 - iVar3) + param_1;
        iVar3 = iVar4;
        iVar5 = FUN_174e_2374(local_a,iVar4);
        if (iVar5 != 0) break;
        iVar3 = FUN_174e_0573(8);
        iVar4 = FUN_174e_0573(6);
        iVar4 = (3 - iVar4) + param_2;
      }
      FUN_1af5_1e4d(local_a,iVar4,iVar2,in_DX);
      in_DX = iVar3;
    }
  }
  return 0;
}

