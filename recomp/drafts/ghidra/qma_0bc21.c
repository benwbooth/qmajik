/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0cd1 at 1af5:0cd1
 * Census entries: 1305:0CD1
 */


undefined2 __cdecl16far FUN_1af5_0cd1(int *param_1)

{
  byte *pbVar1;
  int iVar2;
  undefined4 uVar3;
  int *piVar4;
  int *piVar5;
  int *piVar6;
  int iVar7;
  undefined2 *puVar8;
  int *piVar9;
  int iVar10;
  undefined2 uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined4 local_e;
  
  iVar10 = (int)((ulong)param_1 >> 0x10);
  piVar5 = (int *)param_1;
  pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)((int)piVar5 + 0xd) * 100 +
                    (uint)*(byte *)(piVar5 + 7) * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  uVar13 = 0x141d;
  FUN_141d_3223(piVar5,iVar10,0x3ee,0x4fe3);
  local_e = (int *)*(undefined4 *)
                    ((int)DAT_50ac_000a +
                    *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
                            (uint)*(byte *)(piVar5 + 7) * 8) * 4);
  piVar6 = (int *)local_e;
  iVar2 = (int)((ulong)local_e >> 0x10);
  if (piVar6 == (int *)0x0 && iVar2 == 0) {
    uVar13 = 0x174e;
    FUN_174e_061e(0x141d,0x1a,(char *)s_long_knife_50ae_43f6 + 6);
  }
  if (((iVar2 == iVar10) && (piVar6 == piVar5)) && (*local_e == 0 && piVar6[1] == 0)) {
    uVar13 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar8 = (undefined2 *)
             ((int)DAT_50ac_000a +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
                     (uint)*(byte *)(piVar5 + 7) * 8) * 4);
    puVar8[1] = 0;
    *puVar8 = 0;
    *(undefined2 *)
     ((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
     (uint)*(byte *)(piVar5 + 7) * 8) = 0;
    *(undefined1 *)((int)piVar5 + 0xd) = 0;
    *(undefined1 *)(piVar5 + 7) = 0;
  }
  else {
    while( true ) {
      if (((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) ||
         ((local_e._2_2_ == iVar10 && ((int *)local_e == piVar5)))) break;
      local_e = *(int **)local_e;
    }
    if ((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) {
      FUN_174e_061e(uVar13,0x1f,(char *)s_long_knife_50ae_43f6 + 6);
    }
    uVar3 = *(undefined4 *)((uint)*(byte *)((int)piVar5 + 0x13) * 4 + 0x4187);
    uVar3 = *(undefined4 *)((int)uVar3 + (uint)*(byte *)(piVar5 + 9) * 0xb + 5);
    if ((*(uint *)((int)uVar3 + (uint)*(byte *)((int)piVar5 + 0xf) * 0x21 + 0x1f) & 0x8000) == 0) {
      while ((((int *)local_e)[8] & 1U) != 0) {
        local_e = *(int **)local_e;
      }
    }
    else {
      while ((*local_e != 0 || ((int *)local_e)[1] != 0 &&
             ((*(uint *)((int)*(undefined4 *)local_e + 0x10) & 0x10) != 0))) {
        do {
          local_e = *(int **)local_e;
        } while ((((int *)local_e)[8] & 1U) != 0);
      }
    }
    uVar13 = (undefined2)((ulong)local_e >> 0x10);
    piVar6 = (int *)local_e;
    if (*local_e != 0 || piVar6[1] != 0) {
      iVar2 = piVar5[2];
      uVar11 = (undefined2)((ulong)*(undefined4 *)local_e >> 0x10);
      iVar7 = (int)*(undefined4 *)local_e;
      *(int *)(iVar7 + 6) = piVar5[3];
      *(int *)(iVar7 + 4) = iVar2;
    }
    uVar11 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    uVar12 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar8 = (undefined2 *)
             ((int)DAT_50ac_000a +
             *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
                     (uint)*(byte *)(piVar5 + 7) * 8) * 4);
    if ((puVar8[1] == iVar10) && ((int *)*puVar8 == piVar5)) {
      iVar2 = *local_e;
      piVar9 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
                              (uint)*(byte *)(piVar5 + 7) * 8) * 4);
      piVar9[1] = piVar6[1];
      *piVar9 = iVar2;
      if (*local_e == 0 && piVar6[1] == 0) {
        *(undefined2 *)
         ((int)DAT_5057_0108 + (uint)*(byte *)((int)piVar5 + 0xd) * 400 +
         (uint)*(byte *)(piVar5 + 7) * 8) = 0;
      }
    }
    if (piVar5[2] != 0 || piVar5[3] != 0) {
      iVar2 = *local_e;
      piVar4 = *(int **)(piVar5 + 2);
      ((int *)piVar4)[1] = piVar6[1];
      *piVar4 = iVar2;
    }
    piVar6[1] = 0;
    *local_e = 0;
    piVar5[3] = 0;
    piVar5[2] = 0;
    local_e = param_1;
    while( true ) {
      if ((int *)local_e == (int *)0x0 && local_e._2_2_ == 0) break;
      *(undefined1 *)((int)(int *)local_e + 0xd) = 0;
      *(undefined1 *)((int *)local_e + 7) = 0;
      local_e = *(int **)local_e;
    }
  }
  return 0;
}

