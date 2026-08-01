/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1f73 at 1af5:1f73
 * Census entries: 1305:1F73
 */


undefined2 __cdecl16far FUN_1af5_1f73(int param_1,int param_2,undefined2 param_3,undefined2 param_4)

{
  undefined4 *puVar1;
  bool bVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  uint *puVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined4 local_6;
  
  uVar11 = 0x4fe3;
  if (((param_1 == 0) || (param_2 == 0)) ||
     (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) != 0)) {
    do {
      do {
        do {
          iVar3 = FUN_174e_0573(99,uVar11);
          iVar4 = FUN_174e_0573(0x31);
          iVar5 = FUN_174e_2374(iVar3,iVar4);
        } while (iVar5 == 0);
        bVar2 = false;
        uVar9 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
        iVar5 = (int)DAT_5057_0108;
      } while ((*(int *)(iVar5 + iVar3 * 400 + iVar4 * 8 + 6) != 2) ||
              (*(int *)(iVar5 + iVar3 * 400 + iVar4 * 8 + 2) != 0));
      uVar10 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      puVar8 = (uint *)((int)DAT_50ac_000a + *(int *)(iVar5 + iVar3 * 400 + iVar4 * 8) * 4);
      uVar7 = puVar8[1];
      puVar1 = (undefined4 *)*puVar8;
      local_6 = (undefined4 *)CONCAT22(uVar7,puVar1);
      uVar7 = uVar7 | (uint)puVar1;
      if (uVar7 != 0) {
        while( true ) {
          if ((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) break;
          uVar6 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_6 + 5),
                                *(undefined2 *)((int)(undefined4 *)local_6 + 0x16),0x45c);
          uVar7 = uVar7 | uVar6;
          if (uVar7 != 0) {
            bVar2 = true;
          }
          local_6 = (undefined4 *)*local_6;
        }
      }
    } while (bVar2);
    FUN_1af5_0528(iVar3,iVar4,param_3,param_4);
  }
  else {
    FUN_1af5_0528(param_1,param_2,param_3,param_4);
  }
  return 0;
}

