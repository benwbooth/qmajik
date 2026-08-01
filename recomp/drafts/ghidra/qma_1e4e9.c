/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_0669 at 2de8:0669
 * Census entries: 25F8:0669
 */


/* WARNING: Type propagation algorithm not settling */

int __cdecl16far FUN_2de8_0669(undefined4 param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  char *pcVar5;
  int iVar6;
  int *piVar7;
  int iVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 uVar11;
  
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  uVar11 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
  piVar7 = (int *)((int)DAT_50ac_000a +
                  *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar6 + 0x2b) * 400 +
                          (uint)*(byte *)(iVar6 + 0x2c) * 8) * 4);
  if (*piVar7 != 0 || piVar7[1] != 0) {
    pcVar5 = (char *)s_long_knife_50ae_43f6 + 6;
    uVar1 = *(undefined4 *)
             ((int)DAT_50ac_000a +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(iVar6 + 0x2b) * 400 +
                     (uint)*(byte *)(iVar6 + 0x2c) * 8) * 4);
    uVar10 = (undefined2)((ulong)uVar1 >> 0x10);
    iVar8 = (int)uVar1;
    iVar8 = FUN_141d_2648(*(undefined2 *)(iVar8 + 0x14),*(undefined2 *)(iVar8 + 0x16),0x55,0x4fe3);
    if (pcVar5 == (char *)0x0 && iVar8 == 0) {
      return -1;
    }
  }
  uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  uVar11 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
  piVar7 = (int *)((int)DAT_50ac_000e +
                  *(int *)((int)DAT_5057_0108 +
                           ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(param_2 * 2 + 0x24)) * 400 +
                           ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(param_2 * 2 + 0x10)) * 8 + 2) *
                  4);
  if (*piVar7 != 0 || piVar7[1] != 0) {
    return -1;
  }
  iVar8 = *(int *)((int)DAT_5057_0108 +
                   ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(param_2 * 2 + 0x24)) * 400 +
                   ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(param_2 * 2 + 0x10)) * 8 + 6);
  iVar2 = FUN_2de8_05d2(*(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c),param_2);
  if ((iVar8 == 3) || (iVar8 == 8)) {
    if (iVar2 == 0) {
      return -1;
    }
    iVar8 = *(int *)(*(int *)(*(int *)(param_2 * 2 + 0x19cd) * 4 + 0x38) * 4 + 0x38);
    uVar10 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    iVar2 = (int)DAT_5057_0108;
    if (*(int *)(iVar2 + ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(iVar8 * 2 + 0x24)) * 400 +
                 ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(iVar8 * 2 + 0x10)) * 8 + 6) != 2) {
      iVar8 = 0;
    }
    if ((iVar8 == 0) &&
       (iVar8 = *(int *)(*(int *)(*(int *)(*(int *)(param_2 * 2 + 0x19cd) * 4 + 0x38) * 4 + 0x38) *
                         4 + 0x38),
       *(int *)(iVar2 + ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(iVar8 * 2 + 0x24)) * 400 +
                ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(iVar8 * 2 + 0x10)) * 8 + 6) != 2)) {
      iVar8 = 0;
    }
    iVar3 = *(int *)(*(int *)(*(int *)(param_2 * 2 + 0x19cd) * 4 + 0x3a) * 4 + 0x3a);
    if ((*(int *)(iVar2 + ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(iVar3 * 2 + 0x24)) * 400 +
                  ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(iVar3 * 2 + 0x10)) * 8 + 6) != 2) &&
       (iVar3 = *(int *)(*(int *)(*(int *)(*(int *)(param_2 * 2 + 0x19cd) * 4 + 0x3a) * 4 + 0x3a) *
                         4 + 0x3a),
       *(int *)(iVar2 + ((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(iVar3 * 2 + 0x24)) * 400 +
                ((uint)*(byte *)(iVar6 + 0x2c) + *(int *)(iVar3 * 2 + 0x10)) * 8 + 6) != 2)) {
      if (iVar8 == 0) {
        return -1;
      }
      return iVar8;
    }
  }
  else {
    iVar8 = FUN_2de8_03ea(*(undefined1 *)(iVar6 + 0x2b),*(undefined1 *)(iVar6 + 0x2c));
    FUN_2de8_03ea((uint)*(byte *)(iVar6 + 0x2b) - *(int *)(param_2 * 2 + 0x24),
                  (uint)*(byte *)(iVar6 + 0x2c) - *(int *)(param_2 * 2 + 0x10));
    iVar3 = FUN_2de8_03ea((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(param_2 * 2 + 0x24),
                          (uint)*(byte *)(iVar6 + 0x2c) + *(int *)(param_2 * 2 + 0x10));
    if (iVar2 != 0) {
      if (iVar8 == 2) {
        return param_2;
      }
      if ((iVar8 == 3) && (iVar3 == 2)) {
        return param_2;
      }
      iVar4 = FUN_2de8_0495((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(param_2 * 2 + 0x24),
                            (uint)*(byte *)(iVar6 + 0x2c) + *(int *)(param_2 * 2 + 0x10));
      if (iVar4 == 0) {
        return -1;
      }
      if (iVar8 < iVar3) {
        return -1;
      }
    }
    if (iVar2 != 0) {
      return param_2;
    }
    iVar8 = FUN_2de8_05d2((uint)*(byte *)(iVar6 + 0x2b) + *(int *)(param_2 * 2 + 0x24),
                          (uint)*(byte *)(iVar6 + 0x2c) + *(int *)(param_2 * 2 + 0x10));
    iVar3 = param_2;
  }
  if (iVar8 != 0) {
    return -1;
  }
  return iVar3;
}

