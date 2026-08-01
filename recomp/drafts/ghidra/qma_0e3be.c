/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_13ae at 1d01:13ae
 * Census entries: 1511:13AE
 */


undefined2 __cdecl16far FUN_1d01_13ae(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  int *piVar5;
  char *pcVar6;
  undefined2 uVar7;
  int local_1e;
  int local_1c;
  int local_1a;
  int local_18;
  undefined4 local_16;
  undefined4 local_12;
  
  uVar7 = 0x4fe3;
  local_12 = (int *)0x0;
  local_1a = 0;
  if (DAT_5057_0120 < 5) {
    local_18 = 0xf;
  }
  else if (DAT_5057_0120 < 0xf) {
    local_18 = 0x1e;
  }
  else if (DAT_5057_0120 < 0x1e) {
    local_18 = 0x32;
  }
  else {
    local_18 = 0x4b;
  }
  local_1e = 0;
  do {
    if ((param_1 * 8 + 10 <= local_1e) || (0x28 < local_1e)) {
      return 0;
    }
    iVar2 = FUN_174e_0573(100,uVar7);
    if (iVar2 < local_18) {
      iVar2 = FUN_174e_0573(100,uVar7);
      if (iVar2 < 0x4b) {
LAB_1d01_1467:
        iVar2 = 1;
      }
      else {
        iVar2 = FUN_174e_0573(100,uVar7);
        if (iVar2 < 0x33) {
          iVar2 = 2;
        }
        else {
          iVar2 = 3;
        }
      }
    }
    else {
      iVar2 = FUN_174e_0573(6,uVar7);
      iVar2 = iVar2 + 2;
      if (iVar2 == 3) goto LAB_1d01_1467;
    }
    uVar3 = FUN_1d01_129b(iVar2);
    local_1c = FUN_174e_0573(uVar3);
    local_1c = local_1c + -1;
    if ((DAT_5057_0120 < 6) && (iVar4 = FUN_174e_0573(0x32), iVar4 < 3)) {
      iVar2 = 4;
      local_1c = 0xd;
    }
    else if ((DAT_5057_0120 < 6) && (iVar4 = FUN_174e_0573(0x32), iVar4 < 3)) {
      iVar2 = 1;
      local_1c = 0x12;
    }
    iVar4 = FUN_174e_0573(8,0xffff,0xffff);
    iVar4 = iVar4 + (param_1 * 3) / 5 + -4;
    piVar5 = (int *)FUN_1d01_17b6(iVar2,local_1c,0xffff,iVar4);
    local_16 = (int *)CONCAT22(iVar4,piVar5);
    if (piVar5 == (int *)0x0 && iVar4 == 0) {
      local_1e = local_1e + -1;
    }
    else {
      if ((int *)local_12 == (int *)0x0 && local_12._2_2_ == 0) {
        iVar2 = FUN_174e_0573(100);
        pcVar6 = (char *)s_broad_sword_50ae_43a2 + 5;
        if (iVar2 < DAT_5057_0120) {
          iVar2 = FUN_174e_0573(0x14);
          if (iVar2 < 0xb) {
            uVar3 = 0xfa;
          }
          else {
            uVar3 = 0xdb;
          }
          uVar3 = FUN_31b3_00f9(0x55,0,uVar3,0x413,0);
          FUN_31b3_01cb(piVar5[10],piVar5[0xb],uVar3,pcVar6);
        }
LAB_1d01_1674:
        FUN_1af5_1e4d(0,0,piVar5,iVar4);
      }
      else {
        uVar1 = *(undefined4 *)((uint)*(byte *)((int)piVar5 + 0x13) * 4 + 0x4187);
        uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)(piVar5 + 9) * 0xb + 5);
        if (((*(byte *)((int)(int *)local_12 + 0xb) <= *(byte *)((int)piVar5 + 0xb)) ||
            ((*(uint *)((int)uVar1 + (uint)*(byte *)((int)piVar5 + 0xf) * 0x21 + 0x1f) & 0x8000) !=
             0)) || (iVar2 == 8)) goto LAB_1d01_1674;
        local_1a = local_1a + -1;
        *(undefined1 *)((int)piVar5 + 0xd) = *(undefined1 *)((int)(int *)local_12 + 0xd);
        *(char *)(piVar5 + 7) = (char)((int *)local_12)[7];
        piVar5[3] = local_12._2_2_;
        piVar5[2] = (int)(int *)local_12;
        iVar2 = *local_12;
        piVar5[1] = ((int *)local_12)[1];
        *local_16 = iVar2;
        piVar5[8] = piVar5[8] | 0x10;
        if (*local_16 != 0 || piVar5[1] != 0) {
          uVar3 = (undefined2)((ulong)*(undefined4 *)local_16 >> 0x10);
          iVar2 = (int)*(undefined4 *)local_16;
          *(int *)(iVar2 + 6) = iVar4;
          *(undefined2 *)(iVar2 + 4) = piVar5;
        }
        ((int *)local_12)[1] = iVar4;
        *local_12 = (int)piVar5;
        if (local_1a == 0) {
          local_12 = (int *)0x0;
          goto LAB_1d01_170c;
        }
      }
      if (((int *)local_12 == (int *)0x0 && local_12._2_2_ == 0) &&
         (uVar1 = *(undefined4 *)((uint)*(byte *)((int)piVar5 + 0x13) * 4 + 0x4187),
         uVar1 = *(undefined4 *)((int)uVar1 + (uint)*(byte *)(piVar5 + 9) * 0xb + 5),
         (*(uint *)((int)uVar1 + (uint)*(byte *)((int)piVar5 + 0xf) * 0x21 + 0x1f) & 0x8000) != 0))
      {
        iVar2 = FUN_174e_0573(4);
        local_1a = iVar2 + param_1 / 5 + -1;
        if (local_1a != 0) {
          local_12 = (int *)CONCAT22(iVar4,piVar5);
        }
      }
    }
LAB_1d01_170c:
    local_1e = local_1e + 1;
  } while( true );
}

