/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1a1d at 31b3:1a1d
 * Census entries: 29C3:1A1D
 */


undefined2 __cdecl16far FUN_31b3_1a1d(undefined4 param_1,int param_2,uint param_3)

{
  undefined4 *puVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  uint *puVar8;
  int *piVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined4 local_6;
  
  uVar12 = 0x4fe3;
  uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 6) == 2) {
    uVar11 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar8 = (uint *)((int)DAT_50ac_000a +
                     *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8) * 4);
    uVar6 = puVar8[1];
    puVar1 = (undefined4 *)*puVar8;
    local_6 = (undefined4 *)CONCAT22(uVar6,puVar1);
    uVar6 = uVar6 | (uint)puVar1;
    uVar10 = (undefined2)((ulong)param_1 >> 0x10);
    if (uVar6 != 0) {
      while( true ) {
        if ((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) break;
        iVar5 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_6 + 5),
                              *(undefined2 *)((int)(undefined4 *)local_6 + 0x16),0x8012,uVar12);
        uVar3 = 0;
        if ((uVar6 != 0 || iVar5 != 0) &&
           (uVar3 = FUN_174e_0573(100), (int)uVar3 < *(int *)((int)param_1 + 0x12) * 3)) {
          FUN_141d_2ce5((undefined4 *)local_6,local_6._2_2_,iVar5,uVar6);
          iVar5 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,param_2,param_3);
          if (iVar5 != 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x41c,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
          }
        }
        local_6 = (undefined4 *)*local_6;
        uVar6 = uVar3;
      }
    }
    iVar4 = FUN_31b3_00f9(0x429,0,*(undefined2 *)((int)param_1 + 0x12),0x3f1,0x11);
    *(uint *)(iVar4 + 0xc) = *(uint *)(iVar4 + 0xc) | 1;
    uVar3 = uVar6;
    iVar5 = FUN_31b3_00f9(0x47,0,param_2 << 8 | param_3,0,0);
    uVar7 = uVar3;
    FUN_31b3_01cb(iVar4,uVar6,iVar5,uVar3);
    *(uint *)(iVar5 + 0xc) = *(uint *)(iVar5 + 0xc) | 1;
    uVar10 = FUN_31b3_00f9(0x48,0,0xa7,0x413,0);
    FUN_31b3_01cb(iVar5,uVar3,uVar10,uVar7);
    FUN_1af5_019e(param_2,param_3,iVar4,uVar6);
    uVar10 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
    piVar9 = (int *)((int)DAT_50ac_000e +
                    *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 2) * 4);
    iVar5 = piVar9[1];
    iVar2 = *piVar9;
    if (iVar5 != 0 || iVar2 != 0) {
      FUN_3844_25e7(iVar2,iVar5,iVar4,uVar6);
    }
  }
  return 0;
}

