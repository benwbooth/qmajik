/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_1c43 at 227b:1c43
 * Census entries: 1A8B:1C43
 */


void FUN_227b_1c43(undefined2 param_1,undefined4 param_2,uint param_3,uint param_4)

{
  int *piVar1;
  undefined2 *puVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  int *piVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined4 local_6;
  
  FUN_227b_0076(0x4fe3);
  uVar10 = (undefined2)((ulong)param_2 >> 0x10);
  iVar5 = (int)param_2;
  if (*(int *)(iVar5 + 0x1c) != 0 || *(int *)(iVar5 + 0x1e) != 0) {
    piVar1 = (int *)*(undefined4 *)(iVar5 + 0x1c);
    if (*piVar1 != 0 || ((int *)piVar1)[1] != 0) {
      uVar4 = *(undefined4 *)
               ((uint)*(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar5 + 0x1c) + 0x13) * 4 +
               0x4187);
      uVar4 = *(undefined4 *)
               ((int)uVar4 +
                (uint)*(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar5 + 0x1c) + 0x12) * 0xb + 5)
      ;
      uVar11 = (undefined2)((ulong)uVar4 >> 0x10);
      iVar6 = (int)uVar4 +
              (uint)*(byte *)((int)*(undefined4 *)*(undefined4 *)(iVar5 + 0x1c) + 0xf) * 0x21;
      if (((param_3 != 0) && ((*(uint *)(iVar6 + 0x1d) & param_3) != 0)) || (param_3 == 0)) {
        puVar2 = (undefined2 *)*(undefined4 *)(iVar5 + 0x1c);
        FUN_227b_00cb(*puVar2,((undefined2 *)puVar2)[1],DAT_5a14_0072,DAT_5a14_0074);
      }
      if ((param_4 != 0) && ((*(uint *)(iVar6 + 0x1f) & param_4) != 0)) {
        puVar2 = (undefined2 *)*(undefined4 *)(iVar5 + 0x1c);
        FUN_227b_00cb(*puVar2,((undefined2 *)puVar2)[1],DAT_5a14_0072,DAT_5a14_0074);
      }
    }
    uVar11 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
    iVar6 = (int)*(undefined4 *)(iVar5 + 0x1c);
    if (*(int *)(iVar6 + 4) != 0 || *(int *)(iVar6 + 6) != 0) {
      uVar4 = *(undefined4 *)((int)*(undefined4 *)(iVar5 + 0x1c) + 4);
      uVar4 = *(undefined4 *)((uint)*(byte *)((int)uVar4 + 0x13) * 4 + 0x4187);
      uVar3 = *(undefined4 *)((int)*(undefined4 *)(iVar5 + 0x1c) + 4);
      uVar4 = *(undefined4 *)((int)uVar4 + (uint)*(byte *)((int)uVar3 + 0x12) * 0xb + 5);
      uVar11 = (undefined2)((ulong)uVar4 >> 0x10);
      uVar3 = *(undefined4 *)((int)*(undefined4 *)(iVar5 + 0x1c) + 4);
      iVar6 = (int)uVar4 + (uint)*(byte *)((int)uVar3 + 0xf) * 0x21;
      if (((param_3 != 0) && ((*(uint *)(iVar6 + 0x1d) & param_3) != 0)) || (param_3 == 0)) {
        uVar12 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
        iVar7 = (int)*(undefined4 *)(iVar5 + 0x1c);
        uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
        iVar8 = (int)*(undefined4 *)(iVar5 + 0x1c);
        if ((*(int *)(iVar7 + 6) != *(int *)(iVar8 + 10)) ||
           (*(int *)(iVar7 + 4) != *(int *)(iVar8 + 8))) {
          uVar12 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
          iVar7 = (int)*(undefined4 *)(iVar5 + 0x1c);
          piVar1 = (int *)*(undefined4 *)(iVar5 + 0x1c);
          if ((*(int *)(iVar7 + 6) != ((int *)piVar1)[1]) || (*(int *)(iVar7 + 4) != *piVar1)) {
            uVar12 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
            iVar7 = (int)*(undefined4 *)(iVar5 + 0x1c);
            FUN_227b_00cb(*(undefined2 *)(iVar7 + 4),*(undefined2 *)(iVar7 + 6),DAT_5a14_0076,
                          DAT_5a14_0078);
          }
        }
      }
      if ((param_4 != 0) && ((*(uint *)(iVar6 + 0x1f) & param_4) != 0)) {
        uVar11 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
        iVar6 = (int)*(undefined4 *)(iVar5 + 0x1c);
        uVar12 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
        iVar7 = (int)*(undefined4 *)(iVar5 + 0x1c);
        if ((*(int *)(iVar6 + 6) != *(int *)(iVar7 + 10)) ||
           (*(int *)(iVar6 + 4) != *(int *)(iVar7 + 8))) {
          uVar11 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
          iVar6 = (int)*(undefined4 *)(iVar5 + 0x1c);
          piVar1 = (int *)*(undefined4 *)(iVar5 + 0x1c);
          if ((*(int *)(iVar6 + 6) != ((int *)piVar1)[1]) || (*(int *)(iVar6 + 4) != *piVar1)) {
            uVar11 = (undefined2)((ulong)*(undefined4 *)(iVar5 + 0x1c) >> 0x10);
            iVar6 = (int)*(undefined4 *)(iVar5 + 0x1c);
            FUN_227b_00cb(*(undefined2 *)(iVar6 + 4),*(undefined2 *)(iVar6 + 6),DAT_5a14_0076,
                          DAT_5a14_0078);
          }
        }
      }
    }
  }
  if (*(int *)(iVar5 + 0x18) != 0 || *(int *)(iVar5 + 0x1a) != 0) {
    local_6 = (int *)*(undefined4 *)(iVar5 + 0x18);
    while( true ) {
      if ((int *)local_6 == (int *)0x0 && local_6._2_2_ == 0) break;
      uVar4 = *(undefined4 *)((uint)*(byte *)((int)(int *)local_6 + 0x13) * 4 + 0x4187);
      uVar4 = *(undefined4 *)((int)uVar4 + (uint)*(byte *)((int *)local_6 + 9) * 0xb + 5);
      uVar10 = (undefined2)((ulong)uVar4 >> 0x10);
      iVar5 = (int)uVar4 + (uint)*(byte *)((int)(int *)local_6 + 0xf) * 0x21;
      if ((((param_3 != 0) && ((*(uint *)(iVar5 + 0x1d) & param_3) != 0)) || (param_3 == 0)) &&
         ((((int *)local_6)[8] & 0x10U) == 0)) {
        FUN_227b_00cb((int *)local_6,local_6._2_2_,0,0);
      }
      if (((param_4 != 0) && ((*(uint *)(iVar5 + 0x1f) & param_4) != 0)) &&
         ((((int *)local_6)[8] & 0x10U) == 0)) {
        FUN_227b_00cb((int *)local_6,local_6._2_2_,0,0);
      }
      while( true ) {
        iVar5 = (int)((ulong)local_6 >> 0x10);
        piVar9 = (int *)local_6;
        if ((*local_6 == 0 && piVar9[1] == 0) || ((piVar9[8] & 1U) == 0)) break;
        local_6 = *(int **)local_6;
      }
      if (piVar9 != (int *)0x0 || iVar5 != 0) {
        local_6 = *(int **)local_6;
      }
    }
  }
  if (DAT_5a14_0ec4 != 0) {
    FUN_227b_0453(0x15b7,(char *)s_Opal_gem_50ae_4d61 + 3,0);
    return;
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x15a1,(char *)s_Opal_gem_50ae_4d61 + 3);
}

