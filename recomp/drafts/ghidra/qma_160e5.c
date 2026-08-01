/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_3935 at 227b:3935
 * Census entries: 1A8B:3935
 */


undefined2 __cdecl16far FUN_227b_3935(undefined4 param_1,int *param_2)

{
  undefined4 uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int *piVar6;
  int *piVar7;
  int iVar8;
  undefined2 uVar9;
  uint uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  int *local_1a;
  undefined4 local_16;
  uint local_12;
  uint uStack_10;
  
  uVar12 = 0x4fe3;
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  uVar10 = (uint)((ulong)param_2 >> 0x10);
  piVar6 = (int *)param_2;
  *(undefined1 *)((int)piVar6 + 0xd) = *(undefined1 *)(iVar5 + 0x2b);
  *(undefined1 *)(piVar6 + 7) = *(undefined1 *)(iVar5 + 0x2c);
  local_1a = param_2;
  while( true ) {
    uVar11 = (undefined2)((ulong)local_1a >> 0x10);
    piVar7 = (int *)local_1a;
    if (*local_1a == 0 && piVar7[1] == 0) break;
    local_1a = *(int **)local_1a;
  }
  uVar1 = *(undefined4 *)((uint)*(byte *)((int)piVar6 + 0x13) * 4 + 0x4187);
  uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)(piVar6 + 9) * 0xb + 5);
  uVar3 = 0;
  if ((*(uint *)((int)uVar1 + (uint)*(byte *)((int)piVar6 + 0xf) * 0x21 + 0x1f) & 0x1000) != 0) {
    local_16 = (undefined4 *)*(undefined4 *)(iVar5 + 0x18);
    while( true ) {
      if ((undefined4 *)local_16 == (undefined4 *)0x0 && local_16._2_2_ == 0) break;
      iVar8 = FUN_227b_3807(piVar6,uVar10,(undefined4 *)local_16,local_16._2_2_,uVar12);
      if (iVar8 == 0) {
        uVar2 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_16 + 5),
                              *(undefined2 *)((int)(undefined4 *)local_16 + 0x16),10);
        uVar4 = uVar3 | uVar2;
        if (uVar4 == 0) {
          iVar5 = FUN_141d_2648(piVar6[10],piVar6[0xb],10);
          if (uVar4 == 0 && iVar5 == 0) {
            FUN_1d01_117a((undefined4 *)local_16,local_16._2_2_,10,0,2,0,0);
          }
          else {
            FUN_1d01_117a((undefined4 *)local_16,local_16._2_2_,10,0,*(int *)(iVar5 + 0x12) + 1,0,0)
            ;
          }
        }
        else {
          iVar5 = FUN_141d_2648(piVar6[10],piVar6[0xb],10);
          if (uVar4 == 0 && iVar5 == 0) {
            *(int *)(uVar2 + 0x12) = *(int *)(uVar2 + 0x12) + 1;
          }
          else {
            *(int *)(uVar2 + 0x12) = *(int *)(uVar2 + 0x12) + *(int *)(iVar5 + 0x12);
          }
        }
        FUN_437f_06be(piVar6,uVar10);
        return 0;
      }
      while( true ) {
        if (((undefined4 *)local_16 == (undefined4 *)0x0 && local_16._2_2_ == 0) ||
           ((*(uint *)((undefined4 *)local_16 + 4) & 1) == 0)) break;
        local_16 = (undefined4 *)*local_16;
      }
      if ((undefined4 *)local_16 != (undefined4 *)0x0 || local_16._2_2_ != 0) {
        local_16 = (undefined4 *)*local_16;
      }
    }
  }
  iVar8 = 0;
  local_16 = (undefined4 *)*(undefined4 *)(iVar5 + 0x18);
  do {
    if ((undefined4 *)local_16 == (undefined4 *)0x0 && local_16._2_2_ == 0) {
      if (*(int *)(iVar5 + 0x18) != 0 || *(int *)(iVar5 + 0x1a) != 0) {
        uVar12 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x18) >> 0x10);
        iVar8 = (int)*(undefined4 *)(iVar5 + 0x18);
        *(undefined2 *)(iVar8 + 6) = uVar11;
        *(undefined2 *)(iVar8 + 4) = piVar7;
        iVar8 = *(int *)(iVar5 + 0x18);
        piVar7[1] = *(int *)(iVar5 + 0x1a);
        *local_1a = iVar8;
      }
      FUN_141d_3223(piVar6,uVar10,0x3ee);
      *(uint *)(iVar5 + 0x1a) = uVar10;
      *(undefined2 *)(iVar5 + 0x18) = piVar6;
      *(undefined1 *)((int)piVar6 + 0xd) = 0;
      *(undefined1 *)(piVar6 + 7) = 0;
      uVar3 = uVar10;
      do {
        local_12 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x8010);
        uVar4 = uVar3 | local_12;
        uVar2 = uVar4;
        uStack_10 = uVar3;
        if (uVar4 == 0) {
          local_12 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x8011);
          uVar2 = uVar4 | local_12;
          uStack_10 = uVar4;
          if ((uVar4 | local_12) == 0) {
            return 0;
          }
        }
        uVar3 = uVar2;
        FUN_141d_2ce5(piVar6,uVar10,local_12,uStack_10);
      } while( true );
    }
    if (0x31 < iVar8) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x17ee,(char *)s_Opal_gem_50ae_4d61 + 3);
    }
    do {
      uVar12 = (undefined2)((ulong)local_16 >> 0x10);
      if (((*(uint *)((undefined4 *)local_16 + 4) & 1) == 0) &&
         ((*(uint *)((undefined4 *)local_16 + 4) & 0x10) == 0)) break;
      local_16 = (undefined4 *)*local_16;
    } while ((int)local_16 != 0 || (int)((ulong)local_16 >> 0x10) != 0);
    iVar8 = iVar8 + 1;
    if ((undefined4 *)local_16 != (undefined4 *)0x0 || local_16._2_2_ != 0) {
      local_16 = (undefined4 *)*local_16;
    }
  } while( true );
}

