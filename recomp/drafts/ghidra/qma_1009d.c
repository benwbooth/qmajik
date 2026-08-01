/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_0c1d at 1f48:0c1d
 * Census entries: 1758:0C1D
 */


undefined4 * __cdecl16far FUN_1f48_0c1d(int param_1,uint param_2,int param_3,int param_4)

{
  undefined4 uVar1;
  char cVar2;
  undefined1 uVar3;
  int iVar4;
  undefined4 *puVar5;
  int iVar6;
  byte bVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  undefined2 uVar12;
  undefined2 uVar13;
  undefined2 uVar14;
  undefined2 uVar15;
  undefined4 local_10;
  undefined4 local_c;
  int local_8;
  undefined1 local_6;
  
  uVar13 = 0x1f48;
  uVar15 = 0x4fe3;
  if (param_4 < 1) {
    param_4 = DAT_5057_0120 / 3 + 1;
  }
  if (0x1e < param_4) {
    param_4 = 0x1e;
  }
  if (param_1 < 0) {
    uVar13 = 0x174e;
    param_1 = FUN_174e_0573(0x16,0x4fe3);
    param_1 = param_1 + -1;
  }
  uVar1 = *(undefined4 *)(param_1 * 0xc + 0x3144);
  if ((int)param_2 < 0) {
    iVar4 = FUN_2de8_1bff(uVar13,param_1,param_4);
    if (iVar4 == 0) {
      return (undefined4 *)0x0;
    }
    iVar4 = FUN_174e_0573(iVar4);
    param_2 = iVar4 - 1;
  }
  iVar4 = (int)uVar1 + (int)((ulong)param_2 * 0x32);
  uVar13 = (undefined2)((ulong)uVar1 >> 0x10);
  local_c = (undefined4 *)0x0;
  uVar8 = (uint)((ulong)param_2 * 0x32 >> 0x10);
  for (local_8 = (int)(*(uint *)(iVar4 + 0x30) & 0xc00) >> 10; -1 < local_8; local_8 = local_8 + -1)
  {
    uVar14 = 0x437f;
    puVar5 = (undefined4 *)FUN_437f_00d1();
    local_10 = (undefined4 *)CONCAT22(uVar8,puVar5);
    if ((undefined4 *)local_c == (undefined4 *)0x0 && local_c._2_2_ == 0) {
      local_c = (undefined4 *)CONCAT22(uVar8,puVar5);
      *(undefined2 *)((int)puVar5 + 0xe) = 0;
      *(undefined2 *)(puVar5 + 3) = 0;
      *(undefined2 *)((int)puVar5 + 2) = 0;
      *(undefined2 *)local_10 = 0;
      *(undefined2 *)((int)puVar5 + 6) = 0;
      *(undefined2 *)(puVar5 + 1) = 0;
    }
    else {
      uVar12 = *(undefined2 *)local_c;
      *(undefined2 *)((int)puVar5 + 2) = *(undefined2 *)((int)(undefined4 *)local_c + 2);
      *(undefined2 *)local_10 = uVar12;
      *(int *)((int)puVar5 + 6) = local_c._2_2_;
      *(undefined4 **)(puVar5 + 1) = (undefined4 *)local_c;
      uVar12 = (undefined2)((ulong)*local_10 >> 0x10);
      iVar6 = (int)*local_10;
      *(uint *)(iVar6 + 6) = uVar8;
      *(undefined2 *)(iVar6 + 4) = puVar5;
      *(uint *)((int)(undefined4 *)local_c + 2) = uVar8;
      *(undefined4 **)local_c = puVar5;
    }
    *(byte *)(puVar5 + 0xc) = *(byte *)(iVar4 + 0x21) & 0xfb;
    *(undefined2 *)((int)puVar5 + 10) = 0;
    *(undefined2 *)(puVar5 + 2) = 0;
    *(undefined1 *)((int)puVar5 + 0x27) = (undefined1)param_1;
    *(undefined1 *)(undefined2 *)((int)puVar5 + 0x26) = (undefined1)param_2;
    *(undefined2 *)((int)puVar5 + 0x12) = 0;
    *(undefined2 *)(puVar5 + 4) = 0;
    *(undefined1 *)(undefined2 *)((int)puVar5 + 0x2e) = *(undefined1 *)(iVar4 + 0x12);
    bVar7 = (byte)((uint)*(undefined2 *)(iVar4 + 0x30) >> 0xc);
    if (bVar7 == 10) {
      FUN_174e_0573(3,uVar15);
      uVar14 = 0x174e;
      iVar6 = FUN_174e_0573(10);
      if (iVar6 < 6) {
        *(undefined1 *)((int)puVar5 + 0x2f) = 0;
      }
      else {
        *(undefined1 *)((int)puVar5 + 0x2f) = 6;
      }
    }
    else if (bVar7 == 9) {
      uVar14 = 0x174e;
      cVar2 = FUN_174e_0573(9,uVar15);
      *(char *)((int)puVar5 + 0x2f) = cVar2 + -1;
    }
    else {
      *(byte *)((int)puVar5 + 0x2f) = bVar7;
    }
    if (*(int *)(iVar4 + 4) != 0 || *(int *)(iVar4 + 6) != 0) {
      if (param_3 < 0) {
        iVar6 = func_0x0002fad1(uVar14,iVar4,uVar13,param_4);
        if (iVar6 == 0) {
          param_3 = 0;
        }
        else {
          param_3 = FUN_174e_0573(iVar6);
          param_3 = param_3 + -1;
        }
      }
      FUN_141d_2521(puVar5,uVar8,0x1c,0,param_3,0,0);
    }
    if ((*(uint *)(iVar4 + 0x2e) & 1) == 0) {
      cVar2 = FUN_174e_0573(5);
      *(char *)(puVar5 + 10) = cVar2 + *(char *)(iVar4 + 0x15) + -1;
      if (*(byte *)(puVar5 + 10) < 0x1f) {
        uVar3 = *(undefined1 *)(puVar5 + 10);
      }
      else {
        uVar3 = 0x1e;
      }
      *(undefined1 *)(puVar5 + 10) = uVar3;
      *(undefined1 *)((int)puVar5 + 0x29) = *(undefined1 *)(iVar4 + 0x13);
      *(undefined1 *)(undefined2 *)((int)puVar5 + 0x2a) = *(undefined1 *)(iVar4 + 0x14);
      uVar14 = FUN_141d_1753(*(undefined2 *)(iVar4 + 0xc),*(undefined2 *)(iVar4 + 8),
                             *(undefined2 *)(iVar4 + 10));
      *(undefined2 *)((int)puVar5[5] + 0xe) = uVar14;
      *(undefined2 *)((int)puVar5[5] + 0x10) = *(undefined2 *)((int)puVar5[5] + 0xe);
      uVar9 = *(uint *)(iVar4 + 0x10);
      uVar14 = *(undefined2 *)(iVar4 + 0xe);
      uVar12 = (undefined2)((ulong)puVar5[5] >> 0x10);
      iVar6 = (int)puVar5[5];
      *(uint *)(iVar6 + 0x16) = uVar9;
      *(undefined2 *)(iVar6 + 0x14) = uVar14;
      *(undefined1 *)((int)puVar5[5] + 0x19) = *(undefined1 *)(iVar4 + 0x16);
      *(undefined1 *)((int)puVar5[5] + 0x18) = *(undefined1 *)((int)puVar5[5] + 0x19);
      *(undefined1 *)((int)puVar5[5] + 0x1a) = *(undefined1 *)(iVar4 + 0x20);
      *(undefined1 *)((int)puVar5[5] + 0x1b) = *(undefined1 *)(iVar4 + 0x1f);
      *(undefined1 *)((int)puVar5[5] + 6) = *(undefined1 *)(iVar4 + 0x17);
      *(undefined1 *)((int)puVar5[5] + 7) = *(undefined1 *)(iVar4 + 0x19);
      *(undefined1 *)((int)puVar5[5] + 8) = *(undefined1 *)(iVar4 + 0x1b);
      *(undefined1 *)((int)puVar5[5] + 9) = *(undefined1 *)(iVar4 + 0x18);
      *(undefined1 *)((int)puVar5[5] + 10) = *(undefined1 *)(iVar4 + 0x1a);
      *(undefined1 *)((int)puVar5[5] + 0xb) = *(undefined1 *)(iVar4 + 0x1c);
      *(undefined1 *)((int)puVar5[5] + 0xc) = *(undefined1 *)(iVar4 + 0x1d);
      *(undefined1 *)((int)puVar5[5] + 0xd) = *(undefined1 *)(iVar4 + 0x1e);
    }
    else {
      if (*(char *)((int)puVar5 + 0x27) == '\0') {
        *(char *)(puVar5 + 10) = (char)param_4;
      }
      else {
        cVar2 = FUN_174e_0573(4);
        *(char *)(puVar5 + 10) = cVar2 + (char)param_4 + -1;
      }
      if (*(byte *)(puVar5 + 10) < 0x1f) {
        uVar3 = *(undefined1 *)(puVar5 + 10);
      }
      else {
        uVar3 = 0x1e;
      }
      *(undefined1 *)(puVar5 + 10) = uVar3;
      *(char *)((int)puVar5 + 0x29) =
           (char)(((uint)*(byte *)(iVar4 + 0x13) * (*(byte *)(puVar5 + 10) / 10)) / 4) +
           *(char *)(iVar4 + 0x13);
      *(char *)((int)puVar5 + 0x2a) =
           (char)(((uint)*(byte *)(iVar4 + 0x14) * (*(byte *)(puVar5 + 10) / 10)) / 4) +
           *(char *)(iVar4 + 0x14);
      uVar14 = FUN_141d_1753(*(undefined2 *)(iVar4 + 0xc),
                             *(int *)(iVar4 + 8) + *(byte *)(puVar5 + 10) / 10,
                             *(undefined2 *)(iVar4 + 10));
      *(undefined2 *)((int)puVar5[5] + 0xe) = uVar14;
      *(undefined2 *)((int)puVar5[5] + 0x10) = *(undefined2 *)((int)puVar5[5] + 0xe);
      uVar14 = *(undefined2 *)(iVar4 + 0xe);
      uVar12 = (undefined2)((ulong)puVar5[5] >> 0x10);
      iVar6 = (int)puVar5[5];
      *(undefined2 *)(iVar6 + 0x16) = *(undefined2 *)(iVar4 + 0x10);
      *(undefined2 *)(iVar6 + 0x14) = uVar14;
      if (*(char *)((int)puVar5 + 0x27) == '\0') {
        uVar9 = *(uint *)(iVar4 + 0xe);
        uVar10 = (uint)*(byte *)(puVar5 + 10) * 0xfa;
        uVar14 = (undefined2)((ulong)puVar5[5] >> 0x10);
        iVar6 = (int)puVar5[5];
        *(int *)(iVar6 + 0x16) =
             *(int *)(iVar4 + 0x10) + ((int)uVar10 >> 0xf) + (uint)CARRY2(uVar9,uVar10);
        *(int *)(iVar6 + 0x14) = uVar9 + uVar10;
        if (10 < *(byte *)(puVar5 + 10)) {
          FUN_141d_2521(puVar5,uVar8,0x50,0,*(undefined1 *)(puVar5 + 10),0,0);
        }
        if (0x10 < *(byte *)(puVar5 + 10)) {
          *(byte *)((int)puVar5 + 0x2d) = *(byte *)((int)puVar5 + 0x2d) | 0x40;
        }
        if (0x14 < *(byte *)(puVar5 + 10)) {
          FUN_141d_2521(puVar5,uVar8,0x41,0,*(undefined1 *)(puVar5 + 10),0,0);
        }
        if (0x19 < *(byte *)(puVar5 + 10)) {
          FUN_141d_2521(puVar5,uVar8,9,0,*(undefined1 *)(puVar5 + 10),0,0);
        }
        if (DAT_5057_0120 < 0x14) {
          *(undefined1 *)((int)puVar5[5] + 0x19) = *(undefined1 *)(iVar4 + 0x16);
        }
        else if (DAT_5057_0120 < 0x32) {
          cVar2 = FUN_174e_0573(3);
          *(char *)((int)puVar5[5] + 0x19) = cVar2 + '\x03';
        }
        else if (DAT_5057_0120 < 0x46) {
          cVar2 = FUN_174e_0573(2);
          *(char *)((int)puVar5[5] + 0x19) = cVar2 + '\x02';
        }
        else {
          uVar3 = FUN_174e_0573(2);
          *(undefined1 *)((int)puVar5[5] + 0x19) = uVar3;
        }
      }
      else {
        iVar6 = (uint)*(byte *)(iVar4 + 0x16) - *(byte *)(puVar5 + 10) / 10;
        if (iVar6 < 1) {
          local_6 = 1;
        }
        else {
          local_6 = (undefined1)iVar6;
        }
        *(undefined1 *)((int)puVar5[5] + 0x19) = local_6;
      }
      *(undefined1 *)((int)puVar5[5] + 0x18) = *(undefined1 *)((int)puVar5[5] + 0x19);
      *(char *)((int)puVar5[5] + 0x1a) = *(char *)(iVar4 + 0x20) + *(char *)(puVar5 + 10);
      *(undefined1 *)((int)puVar5[5] + 0x1b) = *(undefined1 *)(iVar4 + 0x1f);
      *(char *)((int)puVar5[5] + 6) = *(char *)(iVar4 + 0x17) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 7) = *(char *)(iVar4 + 0x19) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 8) = *(char *)(iVar4 + 0x1b) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 9) = *(char *)(iVar4 + 0x18) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 10) = *(char *)(iVar4 + 0x1a) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 0xb) = *(char *)(iVar4 + 0x1c) + *(byte *)(puVar5 + 10) / 5;
      *(char *)((int)puVar5[5] + 0xc) = *(char *)(iVar4 + 0x1d) + *(char *)(puVar5 + 10);
      bVar7 = *(char *)(iVar4 + 0x1e) + *(byte *)(puVar5 + 10) / 5;
      uVar9 = (uint)bVar7;
      *(byte *)((int)puVar5[5] + 0xd) = bVar7;
    }
    *(undefined1 *)puVar5[5] = *(undefined1 *)((int)puVar5[5] + 6);
    *(undefined1 *)((int)puVar5[5] + 1) = *(undefined1 *)((int)puVar5[5] + 7);
    *(undefined1 *)((int)puVar5[5] + 2) = *(undefined1 *)((int)puVar5[5] + 8);
    *(undefined1 *)((int)puVar5[5] + 3) = *(undefined1 *)((int)puVar5[5] + 9);
    *(undefined1 *)((int)puVar5[5] + 4) = *(undefined1 *)((int)puVar5[5] + 10);
    *(undefined1 *)((int)puVar5[5] + 5) = *(undefined1 *)((int)puVar5[5] + 0xb);
    uVar3 = FUN_141d_1753(4,param_4,4);
    *(undefined1 *)((int)puVar5[5] + 0x12) = uVar3;
    *(undefined1 *)((int)puVar5[5] + 0x13) = *(undefined1 *)((int)puVar5[5] + 0x12);
    if ((*(uint *)(iVar4 + 0x2e) & 4) != 0) {
      uVar14 = FUN_437f_0424();
      *(uint *)((int)puVar5 + 0x1e) = uVar9;
      *(undefined2 *)(puVar5 + 7) = uVar14;
      FUN_1f48_2962(puVar5,uVar8,param_4);
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x22) & uVar11) != 0) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x3252,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x24) & uVar11) != 0) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x32b2,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x26) & uVar11) != 0) {
        if (uVar11 == 8) {
          *(byte *)((int)puVar5 + 0x2d) = *(byte *)((int)puVar5 + 0x2d) | 0x40;
        }
        else if (uVar11 == 0x10) {
          *(byte *)((int)puVar5 + 0x2d) = *(byte *)((int)puVar5 + 0x2d) | 0x20;
        }
        else {
          uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
          FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x3312,
                        (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
        }
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x28) & uVar11) != 0) {
        if (uVar11 == 0x1000) {
          *(byte *)((int)puVar5 + 0x2d) = *(byte *)((int)puVar5 + 0x2d) | 8;
        }
        else {
          uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
          FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x3372,
                        (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
        }
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x2a) & uVar11) != 0) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x33d2,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x2c) & uVar11) != 0) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x3432,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 0x800;
    for (uVar10 = 0xb; uVar10 < 0x10; uVar10 = uVar10 + 1) {
      if ((uVar10 != 0xc) && ((*(uint *)(iVar4 + 0x2e) & uVar11) != 0)) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x3492,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar11 = 1;
    for (uVar10 = 0; uVar10 < 6; uVar10 = uVar10 + 1) {
      if ((*(uint *)(iVar4 + 0x30) & uVar11) != 0) {
        uVar9 = (uint)((ulong)uVar10 * 6 >> 0x10);
        FUN_2de8_1a2b(puVar5,uVar8,(int)((ulong)uVar10 * 6) + 0x34f2,
                      (char *)s_crow_feather_50ae_4919 + 0xc,*(undefined1 *)(puVar5 + 10));
      }
      uVar11 = uVar11 << 1;
    }
    uVar8 = uVar9;
  }
  return (undefined4 *)local_c;
}

