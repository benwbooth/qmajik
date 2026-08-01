/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_090f at 3844:090f
 * Census entries: 3054:090F
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3844_090f(undefined4 param_1)

{
  undefined4 *puVar1;
  bool bVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  int in_DX;
  uint uVar6;
  int iVar7;
  int iVar8;
  undefined2 uVar9;
  undefined4 *local_12;
  int iStack_10;
  undefined4 *local_e;
  
  iVar3 = FUN_3bd6_2237((int)param_1,param_1._2_2_,0x4fe3);
  *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar3;
  uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  iVar3 = FUN_141d_0ea1(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                        *(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                        *(undefined1 *)((int)_DAT_5057_0143 + 0x2c));
  if (in_DX == 0 && iVar3 == 0) {
    uVar4 = 0;
  }
  else {
    uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar3 = (int)_DAT_5057_0143;
    uVar5 = (uint)*(byte *)((int)param_1 + 0x2b) - (uint)*(byte *)(iVar3 + 0x2b);
    uVar4 = (int)uVar5 >> 0xf;
    if (((int)((uVar5 ^ uVar4) - uVar4) < 5) &&
       (uVar5 = (uint)*(byte *)((int)param_1 + 0x2c) - (uint)*(byte *)(iVar3 + 0x2c),
       uVar4 = (int)uVar5 >> 0xf, (int)((uVar5 ^ uVar4) - uVar4) < 5)) {
      *(byte *)(iVar3 + 0x30) = *(byte *)(iVar3 + 0x30) | 4;
      iVar3 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),
                            0x88);
      if (iVar3 != 0 || uVar4 != 0) {
        return 1;
      }
      FUN_141d_2521((int)param_1,param_1._2_2_,0x88,0,0,0,0);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x144,0x5ff0);
    }
  }
  iVar3 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x88);
  if (iVar3 != 0 || uVar4 != 0) {
    bVar2 = false;
    uVar9 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar7 = (int)_DAT_5057_0143;
    puVar1 = (undefined4 *)*(undefined4 *)(iVar7 + 0x18);
    while( true ) {
      local_12 = (undefined4 *)puVar1;
      iStack_10 = (int)((ulong)puVar1 >> 0x10);
      if (local_12 == (undefined4 *)0x0 && iStack_10 == 0) break;
      if ((*(uint *)(local_12 + 4) & 4) != 0) {
        bVar2 = true;
        break;
      }
      puVar1 = (undefined4 *)*puVar1;
    }
    if ((!bVar2) && (*(int *)(iVar7 + 0x1c) != 0 || *(int *)(iVar7 + 0x1e) != 0)) {
      local_e = (undefined4 *)*(undefined4 *)(iVar7 + 0x1c);
      for (iVar8 = 0; iVar8 < 0x10; iVar8 = iVar8 + 1) {
        puVar1 = (undefined4 *)*local_e;
        while( true ) {
          local_12 = (undefined4 *)puVar1;
          iStack_10 = (int)((ulong)puVar1 >> 0x10);
          if (local_12 == (undefined4 *)0x0 && iStack_10 == 0) break;
          if ((*(uint *)(local_12 + 4) & 4) != 0) {
            bVar2 = true;
            break;
          }
          puVar1 = (undefined4 *)*puVar1;
        }
        if (bVar2) break;
        local_e = (undefined4 *)CONCAT22(local_e._2_2_,(undefined4 *)local_e + 1);
      }
    }
    if (bVar2) {
      uVar4 = (uint)*(byte *)((int)param_1 + 0x2b) - (uint)*(byte *)(iVar7 + 0x2b);
      uVar5 = (int)uVar4 >> 0xf;
      if (((int)((uVar4 ^ uVar5) - uVar5) < 6) &&
         (uVar4 = (uint)*(byte *)((int)param_1 + 0x2c) - (uint)*(byte *)(iVar7 + 0x2c),
         uVar5 = (int)uVar4 >> 0xf, (int)((uVar4 ^ uVar5) - uVar5) < 6)) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x15a,0x5ff0);
        uVar9 = FUN_1f48_005f(DAT_5057_0143,DAT_5057_0145);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar9,uVar5);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x160,0x5ff0);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      *(byte *)(iVar7 + 0x30) = *(byte *)(iVar7 + 0x30) & 0xfb;
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x19f,0x5ff0);
    }
    uVar5 = (uint)*(byte *)((int)param_1 + 0x2b) - (uint)*(byte *)(iVar7 + 0x2b);
    uVar6 = (int)uVar5 >> 0xf;
    if (((6 < (int)((uVar5 ^ uVar6) - uVar6)) ||
        (uVar5 = (uint)*(byte *)((int)param_1 + 0x2c) - (uint)*(byte *)(iVar7 + 0x2c),
        uVar6 = (int)uVar5 >> 0xf, 6 < (int)((uVar5 ^ uVar6) - uVar6))) &&
       (*(byte *)(iVar7 + 0x30) = *(byte *)(iVar7 + 0x30) & 0xfb, iVar3 != 0 || uVar4 != 0)) {
      FUN_141d_2a22((int)param_1,param_1._2_2_,iVar3,uVar4);
    }
  }
  return 1;
}

