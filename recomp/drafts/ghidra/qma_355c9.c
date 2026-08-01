/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0639 at 44f9:0639
 * Census entries: 3D09:0639
 */


undefined2 __cdecl16far FUN_44f9_0639(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  int local_6;
  int local_4;
  
  uVar6 = 0x4fe3;
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  uVar1 = (uint)*(byte *)((int)param_1 + 0x2b);
  uVar2 = (uint)*(byte *)((int)param_1 + 0x2c);
  iVar4 = 1;
  do {
    if (7 < iVar4) {
      FUN_1af5_1f73(0,0,param_2,param_3,uVar6);
      return 1;
    }
    for (local_6 = uVar1 - iVar4; local_6 <= (int)(uVar1 + iVar4); local_6 = local_6 + 1) {
      iVar3 = FUN_1af5_1b6a(local_6,uVar2 + iVar4);
      if (iVar3 != 0) {
        FUN_1af5_1f73(local_6,uVar2 + iVar4,param_2,param_3);
        return 1;
      }
      iVar3 = FUN_1af5_1b6a(local_6,uVar2 - iVar4);
      if (iVar3 != 0) {
        FUN_1af5_1f73(local_6,uVar2 - iVar4,param_2,param_3);
        return 1;
      }
    }
    for (local_4 = uVar2 - iVar4; local_4 <= (int)(uVar2 + iVar4); local_4 = local_4 + 1) {
      iVar3 = FUN_1af5_1b6a(uVar1 + iVar4,local_4);
      if (iVar3 != 0) {
        FUN_1af5_1f73(uVar1 + iVar4,local_4,param_2,param_3,uVar6);
        return 1;
      }
      iVar3 = FUN_1af5_1b6a(uVar1 - iVar4,local_4);
      if (iVar3 != 0) {
        FUN_1af5_1f73(uVar1 - iVar4,local_4,param_2,param_3);
        return 1;
      }
    }
    iVar4 = iVar4 + 1;
  } while( true );
}

