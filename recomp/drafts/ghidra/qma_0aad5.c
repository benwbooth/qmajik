/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_35f5 at 174e:35f5
 * Census entries: 0F5E:35F5
 */


undefined2 __cdecl16far FUN_174e_35f5(int param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  bVar1 = false;
  iVar3 = param_1;
  while (iVar3 = iVar3 + 1, iVar4 = param_2, iVar3 < param_1 + 6) {
    while (iVar4 = iVar4 + 1, iVar4 < param_2 + 6) {
      if (param_1 + 1 == iVar3) {
        FUN_1af5_0afe(iVar3,iVar4,3,0);
        iVar2 = FUN_174e_0573(0x14);
        if (iVar2 < 2) {
          FUN_1d01_000d(iVar3,iVar4,0x29);
          bVar1 = true;
        }
      }
      if (param_2 + 1 == iVar4) {
        FUN_1af5_0afe(iVar3,iVar4,3,0);
        iVar2 = FUN_174e_0573(0x14);
        if (iVar2 < 2) {
          FUN_1d01_000d(iVar3,iVar4,0x29);
          bVar1 = true;
        }
      }
      if (param_1 + 5 == iVar3) {
        FUN_1af5_0afe(iVar3,iVar4,3,0);
        iVar2 = FUN_174e_0573(0x14);
        if (iVar2 < 2) {
          FUN_1d01_000d(iVar3,iVar4,0x29);
          bVar1 = true;
        }
      }
      if (param_2 + 5 == iVar4) {
        FUN_1af5_0afe(iVar3,iVar4,3,0);
        iVar2 = FUN_174e_0573(0x14);
        if (iVar2 < 2) {
          FUN_1d01_000d(iVar3,iVar4,0x29);
          bVar1 = true;
        }
      }
    }
  }
  if (!bVar1) {
    FUN_1d01_000d(param_1 + 3,param_2 + 5,0x27,uVar5);
  }
  FUN_1d01_172c(DAT_5057_0120,DAT_5057_0120 / 5 + 1,param_1 + 3,param_2 + 3);
  return 0;
}

