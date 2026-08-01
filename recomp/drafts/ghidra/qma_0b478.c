/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0528 at 1af5:0528
 * Census entries: 1305:0528
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_1af5_0528(int param_1,int param_2,undefined4 param_3)

{
  byte *pbVar1;
  int *piVar2;
  undefined2 *puVar3;
  undefined4 *puVar4;
  undefined4 uVar5;
  char cVar6;
  int iVar7;
  int *piVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  int iVar11;
  undefined4 *local_a;
  int iStack_8;
  
  pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  uVar9 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) == 0) {
    for (iVar7 = 1;
        (uVar10 = (undefined2)((ulong)DAT_50ac_000e >> 0x10),
        piVar8 = (int *)((int)DAT_50ac_000e + iVar7 * 4), *piVar8 != 0 || piVar8[1] != 0 &&
        (iVar7 < 0x41)); iVar7 = iVar7 + 1) {
    }
    if (iVar7 < 0x41) {
      *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) = iVar7;
      uVar9 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar8 = (int *)((int)DAT_50ac_000e + iVar7 * 4);
      piVar8[1] = param_3._2_2_;
      *piVar8 = (int)param_3;
    }
    else {
      FUN_174e_061e(0x1af5,DAT_509f_002a,DAT_509f_002c,0x4fe3);
    }
  }
  else {
    FUN_174e_061e(0x1af5,0x16,(char *)s_long_knife_50ae_43f6 + 6,0x4fe3);
  }
  *(undefined1 *)((int)param_3 + 0x2c) = (undefined1)param_2;
  *(undefined1 *)((int)param_3 + 0x2b) = (undefined1)param_1;
  FUN_141d_32ee((int)param_3,param_3._2_2_,0x3f0);
  if (*(int *)((int)param_3 + 0x1c) != 0 || *(int *)((int)param_3 + 0x1e) != 0) {
    piVar2 = (int *)*(undefined4 *)((int)param_3 + 0x1c);
    if (*piVar2 != 0 || ((int *)piVar2)[1] != 0) {
      *(undefined1 *)((int)*(undefined4 *)*(undefined4 *)((int)param_3 + 0x1c) + 0xd) =
           (undefined1)param_1;
      *(undefined1 *)((int)*(undefined4 *)*(undefined4 *)((int)param_3 + 0x1c) + 0xe) =
           (undefined1)param_2;
      puVar3 = (undefined2 *)*(undefined4 *)((int)param_3 + 0x1c);
      FUN_141d_3223(*puVar3,((undefined2 *)puVar3)[1],0x3f0);
    }
    uVar9 = (undefined2)((ulong)*(undefined4 *)((int)param_3 + 0x1c) >> 0x10);
    iVar7 = (int)*(undefined4 *)((int)param_3 + 0x1c);
    if (*(int *)(iVar7 + 4) != 0 || *(int *)(iVar7 + 6) != 0) {
      piVar2 = (int *)*(undefined4 *)((int)param_3 + 0x1c);
      uVar9 = (undefined2)((ulong)*(undefined4 *)((int)param_3 + 0x1c) >> 0x10);
      iVar7 = (int)*(undefined4 *)((int)param_3 + 0x1c);
      if ((((int *)piVar2)[1] != *(int *)(iVar7 + 6)) || (*piVar2 != *(int *)(iVar7 + 4))) {
        uVar5 = *(undefined4 *)((int)*(undefined4 *)((int)param_3 + 0x1c) + 4);
        *(undefined1 *)((int)uVar5 + 0xd) = (undefined1)param_1;
        uVar5 = *(undefined4 *)((int)*(undefined4 *)((int)param_3 + 0x1c) + 4);
        *(undefined1 *)((int)uVar5 + 0xe) = (undefined1)param_2;
        uVar9 = (undefined2)((ulong)*(undefined4 *)((int)param_3 + 0x1c) >> 0x10);
        iVar7 = (int)*(undefined4 *)((int)param_3 + 0x1c);
        FUN_141d_3223(*(undefined2 *)(iVar7 + 4),*(undefined2 *)(iVar7 + 6),0x3f0);
      }
    }
  }
  if (DAT_5057_006c != 0) {
    uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar7 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                          *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                          *(undefined1 *)((int)param_3 + 0x2b),*(undefined1 *)((int)param_3 + 0x2c))
    ;
    if ((iVar7 != 0) &&
       (iVar7 = FUN_141d_1a33(*(undefined1 *)((int)param_3 + 0x2b),
                              *(undefined1 *)((int)param_3 + 0x2c)), iVar7 != 0)) {
      FUN_1000_16bc((((uint)*(byte *)((int)param_3 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                    (((uint)*(byte *)((int)param_3 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3,
                    DAT_5057_0110,DAT_5057_0112,0);
      FUN_1000_11c6((((uint)*(byte *)((int)param_3 + 0x2b) - DAT_5057_0114) + 1) * DAT_6194_098b,
                    (((uint)*(byte *)((int)param_3 + 0x2c) - DAT_5057_0116) + 1) * DAT_6194_09a3);
      if ((*(byte *)((int)_DAT_5057_0143 + 0x2d) & 0x10) == 0) {
        DAT_5057_0060 = *(char *)((int)param_3 + 0x2e);
      }
      else {
        cVar6 = FUN_174e_0573(0x3a);
        DAT_5057_0060 = cVar6 + '@';
      }
      FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
      pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)param_3 + 0x2b) * 100 +
                        (uint)*(byte *)((int)param_3 + 0x2c) * 2 + 1);
      *pbVar1 = *pbVar1 & 0xfe;
      *(undefined1 *)
       ((int)DAT_5057_013b + (uint)*(byte *)((int)param_3 + 0x2b) * 100 +
       (uint)*(byte *)((int)param_3 + 0x2c) * 2) = *(undefined1 *)((int)param_3 + 0x2e);
    }
    if (((*(byte *)((int)param_3 + 0x30) & 0x10) == 0) &&
       ((*(byte *)((int)param_3 + 0x30) & 0x20) == 0)) {
      puVar4 = (undefined4 *)
               *(undefined4 *)
                ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4
                );
      while( true ) {
        local_a = (undefined4 *)puVar4;
        iStack_8 = (int)((ulong)puVar4 >> 0x10);
        if (local_a == (undefined4 *)0x0 && iStack_8 == 0) break;
        if ((DAT_5057_0145 == param_3._2_2_) && (DAT_5057_0143 == (int)param_3)) {
          FUN_141d_3151(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x45e,
                        (int)param_3,param_3._2_2_);
        }
        FUN_141d_3151(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),0x3f1,
                      (int)param_3,param_3._2_2_);
        puVar4 = (undefined4 *)*puVar4;
      }
      uVar5 = *(undefined4 *)
               ((int)DAT_50ac_0012 +
               *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
      iVar11 = (int)((ulong)uVar5 >> 0x10);
      iVar7 = (int)uVar5;
      if (iVar7 != 0 || iVar11 != 0) {
        if ((DAT_5057_0145 == param_3._2_2_) && (DAT_5057_0143 == (int)param_3)) {
          FUN_141d_3151(iVar7,iVar11,0x45e,(int)param_3,param_3._2_2_);
        }
        FUN_141d_3151(iVar7,iVar11,0x3f1,(int)param_3,param_3._2_2_);
      }
    }
  }
  return 0;
}

