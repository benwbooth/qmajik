/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_17b6 at 1d01:17b6
 * Census entries: 1511:17B6
 */


int * __cdecl16far
FUN_1d01_17b6(int param_1,int param_2,uint param_3,uint param_4,int param_5,int param_6)

{
  uint uVar1;
  undefined4 uVar2;
  long lVar3;
  char cVar4;
  undefined2 uVar5;
  int *piVar6;
  undefined2 uVar7;
  uint uVar8;
  uint uVar9;
  int iVar10;
  int local_2e;
  int iStack_2c;
  int iStack_28;
  undefined4 local_26;
  undefined4 local_22;
  undefined4 local_1e;
  undefined4 local_1a;
  int local_16;
  uint uStack_14;
  uint *local_a;
  
  if (0x1e < (int)param_4) {
    param_4 = 0x1e;
  }
  if ((int)param_4 < 1) {
    param_4 = 1;
  }
  uVar2 = *(undefined4 *)(param_1 * 4 + 0x4187);
  iVar10 = (int)uVar2;
  uVar7 = (undefined2)((ulong)uVar2 >> 0x10);
  if (param_2 == -1) {
    uVar5 = FUN_1d01_129b(param_1,0x4fe3);
    param_2 = FUN_174e_0573(uVar5);
    param_2 = param_2 + -1;
  }
  uVar2 = *(undefined4 *)(iVar10 + param_2 * 0xb + 5);
  local_2e = (int)uVar2;
  iStack_28 = (int)((ulong)uVar2 >> 0x10);
  if ((int)param_3 < 0) {
    iVar10 = FUN_1d01_121d(local_2e,iStack_28,param_4,*(undefined2 *)(iVar10 + param_2 * 0xb + 9));
    if (iVar10 < 1) {
      return (int *)0x0;
    }
    iVar10 = FUN_174e_0573(iVar10);
    param_3 = iVar10 - 1;
  }
  iStack_2c = iStack_28;
  local_22 = (int *)0x0;
  local_2e = local_2e + (int)((ulong)param_3 * 0x21);
  uVar8 = (uint)((ulong)param_3 * 0x21 >> 0x10);
  while (uStack_14 = uVar8, local_2e != 0 || iStack_2c != 0) {
    piVar6 = (int *)FUN_437f_0342();
    local_26 = (int *)CONCAT22(uVar8,piVar6);
    if ((int *)local_22 == (int *)0x0 && local_22._2_2_ == 0) {
      local_22 = (int *)CONCAT22(uVar8,piVar6);
    }
    else {
      ((int *)local_22)[8] = ((int *)local_22)[8] | 1;
      piVar6[3] = local_22._2_2_;
      piVar6[2] = (int)(int *)local_22;
      iVar10 = *local_22;
      piVar6[1] = ((int *)local_22)[1];
      *local_26 = iVar10;
      if (*local_26 != 0 || piVar6[1] != 0) {
        piVar6[8] = piVar6[8] | 1;
        uVar7 = (undefined2)((ulong)*(undefined4 *)local_26 >> 0x10);
        iVar10 = (int)*(undefined4 *)local_26;
        *(uint *)(iVar10 + 6) = uVar8;
        *(undefined2 *)(iVar10 + 4) = piVar6;
      }
      ((int *)local_22)[1] = uVar8;
      *local_22 = (int)piVar6;
    }
    piVar6[4] = param_4;
    *(undefined1 *)((int)piVar6 + 0xb) = *(undefined1 *)(local_2e + 0x14);
    *(undefined1 *)(piVar6 + 6) = *(undefined1 *)(local_2e + 0x13);
    *(undefined1 *)((int)piVar6 + 0xf) = (undefined1)param_3;
    *(undefined1 *)((int)piVar6 + 0x13) = (undefined1)param_1;
    *(undefined1 *)(piVar6 + 9) = (undefined1)param_2;
    uStack_14 = uVar8;
    if ((*(uint *)(local_2e + 0x1f) & 0x200) != 0) {
      uVar7 = FUN_141d_1753(*(undefined2 *)(local_2e + 8),*(undefined2 *)(local_2e + 4),
                            *(undefined2 *)(local_2e + 6));
      FUN_1d01_117a(piVar6,uVar8,0x40a,0,uVar7,0x40a,0);
    }
    if (param_5 < 0) {
      iVar10 = FUN_1d01_1249(local_2e,iStack_2c,param_4);
      if (iVar10 == 0) {
        param_5 = 0;
      }
      else {
        iVar10 = FUN_174e_0573(iVar10);
        param_5 = (iVar10 + -1) * 2;
      }
    }
    if (*(char *)(local_2e + 0x13) == '\0') {
      *(undefined1 *)(piVar6 + 5) = 10;
    }
    else {
      uStack_14 = (uint)*(byte *)(local_2e + 0x13) % 10;
      *(char *)(piVar6 + 5) = (char)((ulong)(uint)*(byte *)(local_2e + 0x13) / 10) + '\x02';
    }
    cVar4 = FUN_174e_0573(piVar6[4]);
    *(char *)(piVar6 + 5) = (char)piVar6[5] + cVar4;
    if (*(int *)(local_2e + 0x15) != 0 || *(int *)(local_2e + 0x17) != 0) {
      iVar10 = *(int *)((int)*(undefined4 *)(local_2e + 0x15) + param_5 * 2) * 0x10;
      local_1e = (undefined2 *)
                 CONCAT22((char *)s_long_knife_50ae_43f6 + 8,(undefined2 *)(iVar10 + 10));
      cVar4 = FUN_141d_1753(*(undefined2 *)(iVar10 + 0x16),*(undefined2 *)(iVar10 + 0x12),
                            *(undefined2 *)(iVar10 + 0x14));
      *(char *)(piVar6 + 5) = (char)piVar6[5] + cVar4;
      FUN_1d01_117a(piVar6,uVar8,4,0,*local_1e,0,0);
    }
    if ((*(uint *)(local_2e + 0x1f) & 0x800) != 0) {
      uVar7 = FUN_141d_1753(0,*(uint *)(local_2e + 0x1f) & 0xff,4);
      FUN_1d01_117a(piVar6,uVar8,10,0,uVar7,0,0);
    }
    if ((*(uint *)(local_2e + 0x1f) & 0x400) == 0) {
      piVar6[8] = piVar6[8] | 8;
    }
    if ((param_1 < 4) || (6 < param_1)) {
      if (((*(uint *)(local_2e + 0x1f) & 0x200) != 0) &&
         (iVar10 = FUN_174e_0573(0x14), iVar10 < 0xe)) {
        piVar6[8] = piVar6[8] | 0x200;
        if ((int)param_4 < 3) {
          uVar7 = 0;
        }
        else {
          uStack_14 = (int)param_4 % 4;
          uVar7 = FUN_174e_0573((int)param_4 / 4);
        }
        FUN_1d01_117a(piVar6,uVar8,0x9b,0,uVar7,0x40a,0);
        iVar10 = FUN_174e_0573(0x14);
        if (iVar10 < 0xb) break;
      }
      if (((*(uint *)(local_2e + 0x1d) & 0x400) != 0) &&
         (iVar10 = FUN_174e_0573(0x14), iVar10 < 0xe)) {
        piVar6[8] = piVar6[8] | 0x100;
        if ((int)param_4 < 3) {
          iVar10 = 0;
        }
        else {
          iVar10 = FUN_174e_0573(3);
          uStack_14 = (int)param_4 % 3;
          iVar10 = (iVar10 + (int)param_4 / 3) * 2;
        }
        FUN_1d01_117a(piVar6,uVar8,0x99,0,iVar10,0x408,0);
        if ((int)param_4 < 3) {
          uVar7 = 0;
        }
        else {
          uStack_14 = (int)param_4 % 3;
          uVar7 = FUN_174e_0573((int)param_4 / 3);
        }
        FUN_1d01_117a(piVar6,uVar8,0x9a,0,uVar7,0x409,0);
        iVar10 = FUN_174e_0573(0x14);
        if (iVar10 < 0xb) break;
      }
      if (param_6 < 0) {
        iVar10 = FUN_1d01_12d3(local_2e,iStack_2c,param_4);
        if (iVar10 == 0) break;
        uVar7 = FUN_174e_0573(iVar10);
        param_6 = FUN_1d01_134d(local_2e,iStack_2c,uVar7);
      }
      local_a = (uint *)CONCAT22((int)((ulong)*(undefined4 *)(local_2e + 0x19) >> 0x10),
                                 (uint *)((int)*(undefined4 *)(local_2e + 0x19) + param_6 * 2));
      while (*local_a != 0) {
        uStack_14 = (uint)((ulong)*local_a * 10 >> 0x10);
        local_1a = (uint *)CONCAT22((char *)s_long_knife_50ae_43f6 + 8,
                                    (uint *)((int)((ulong)*local_a * 10) + 0x676));
        while( true ) {
          if ((uint *)local_1a == (uint *)0x0 && local_1a._2_2_ == 0) break;
          if ((*local_1a & 0x8000) == 0) {
            uVar1 = ((uint *)local_1a)[3];
            uVar7 = 0;
            uVar9 = uStack_14;
          }
          else {
            lVar3 = (ulong)(*local_1a & 0x7fff) * 0x21;
            uVar7 = *(undefined2 *)((int)lVar3 + 0xb);
            uVar9 = (uint)((ulong)lVar3 >> 0x10);
            uVar1 = param_4;
          }
          uVar7 = FUN_31b3_00f9(*local_1a,uVar7,uVar1,((uint *)local_1a)[2],((uint *)local_1a)[1]);
          if (((uint *)local_1a)[4] == 0) {
            uStack_14 = uVar8;
            FUN_1d01_1e0b(piVar6 + 10,uVar8,uVar7,uVar9,0);
            local_1a = (uint *)0x0;
          }
          else {
            FUN_1d01_1e0b(piVar6 + 10,uVar8,uVar7,uVar9,1);
            uStack_14 = (uint)((ulong)((uint *)local_1a)[4] * 10 >> 0x10);
            local_1a = (uint *)CONCAT22((char *)s_long_knife_50ae_43f6 + 8,
                                        (uint *)((int)((ulong)((uint *)local_1a)[4] * 10) + 0x676));
          }
        }
        local_a = (uint *)CONCAT22(local_a._2_2_,(uint *)local_a + 1);
      }
    }
    iStack_2c = 0;
    uVar8 = uStack_14;
    local_2e = 0;
  }
  uVar7 = (undefined2)((ulong)local_26 >> 0x10);
  piVar6 = (int *)local_26;
  if ((piVar6[8] & 0x200U) == 0) {
    if ((piVar6[8] & 0x100U) == 0) goto LAB_1d01_1dfe;
    uVar8 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x80);
    uVar8 = uStack_14 | uVar8;
    if (uVar8 == 0) goto LAB_1d01_1dfe;
    iVar10 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x99);
    uStack_14 = uVar8;
    if (iVar10 != 0 || uVar8 != 0) {
      lVar3 = (ulong)*(uint *)(iVar10 + 0x12) * 0xffff;
      uStack_14 = (uint)((ulong)lVar3 >> 0x10);
      *(undefined2 *)(iVar10 + 0x12) = (int)lVar3;
    }
    local_16 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x9a);
  }
  else {
    uVar8 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x80);
    uStack_14 = uStack_14 | uVar8;
    if (uStack_14 == 0) goto LAB_1d01_1dfe;
    local_16 = FUN_141d_2648(piVar6[10],piVar6[0xb],0x9b);
  }
  if (local_16 != 0 || uStack_14 != 0) {
    *(int *)(local_16 + 0x12) = -*(int *)(local_16 + 0x12);
  }
LAB_1d01_1dfe:
  return (int *)local_22;
}

