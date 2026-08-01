/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_0eef at 1d01:0eef
 * Census entries: 1511:0EEF
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __cdecl16far FUN_1d01_0eef(int param_1,int param_2)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  int iVar3;
  uint uVar4;
  char *pcVar5;
  int iVar6;
  undefined4 local_14;
  undefined4 *local_c;
  int iStack_a;
  uint local_8;
  char *pcStack_6;
  
  if ((*(byte *)((int)_DAT_5057_0143 + 0x2d) & 0x10) == 0) {
    pcStack_6 = (char *)s_long_knife_50ae_43f6 + 6;
    uVar1 = *(undefined4 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
    local_8 = FUN_141d_2693((int)uVar1,(int)((ulong)uVar1 >> 0x10),0x413,0x4fe3);
    if (pcStack_6 == (char *)0x0 && local_8 == 0) {
      pcVar5 = (char *)s_long_knife_50ae_43f6 + 6;
      uVar1 = *(undefined4 *)
               ((int)DAT_50ac_000e +
               *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) * 4);
      iVar6 = (int)((ulong)uVar1 >> 0x10);
      iVar3 = (int)uVar1;
      if (iVar3 != 0 || iVar6 != 0) {
        uVar4 = 0;
        if (((*(byte *)(iVar3 + 0x2d) & 0x20) == 0) ||
           ((*(byte *)((int)_DAT_5057_0143 + 0x2d) & 0x40) != 0)) {
          uVar4 = (uint)*(byte *)(iVar3 + 0x2e);
        }
        iVar3 = FUN_141d_2693(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),0x413);
        if ((pcVar5 != (char *)0x0 || iVar3 != 0) && (uVar4 != 0)) {
          if (*(int *)(iVar3 + 0x12) == 0xfa) {
            uVar4 = (uint)DAT_50ae_40e2;
          }
          else {
            uVar4 = *(uint *)(iVar3 + 0x12);
          }
        }
        if (uVar4 != 0) {
          return uVar4;
        }
      }
      pcStack_6 = (char *)s_long_knife_50ae_43f6 + 6;
      puVar2 = (undefined4 *)
               *(undefined4 *)
                ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4
                );
      while( true ) {
        local_c = (undefined4 *)puVar2;
        iStack_a = (int)((ulong)puVar2 >> 0x10);
        if (local_c == (undefined4 *)0x0 && iStack_a == 0) break;
        pcVar5 = pcStack_6;
        if ((*(uint *)(local_c + 4) & 0x10) == 0) {
          local_8 = FUN_141d_2693(*(undefined2 *)(local_c + 5),*(undefined2 *)((int)local_c + 0x16),
                                  0x413);
          pcVar5 = (char *)((uint)pcStack_6 | local_8);
          if ((pcVar5 != (char *)0x0) && (*(int *)(local_8 + 0x12) != 0xfa)) goto LAB_1d01_10b9;
        }
        uVar4 = FUN_141d_2648(*(undefined2 *)(local_c + 5),*(undefined2 *)((int)local_c + 0x16),0x55
                             );
        pcStack_6 = (char *)((uint)pcVar5 | uVar4);
        if ((pcStack_6 == (char *)0x0) && ((*(uint *)(local_c + 4) & 0x10) == 0)) {
          uVar1 = *(undefined4 *)((uint)*(byte *)((int)local_c + 0x13) * 4 + 0x4187);
          local_14 = (byte *)CONCAT22((int)((ulong)uVar1 >> 0x10),
                                      (byte *)((int)uVar1 +
                                              (uint)*(byte *)((int)local_c + 0x12) * 0xb));
          goto LAB_1d01_116b;
        }
        puVar2 = (undefined4 *)*puVar2;
      }
      local_14 = (byte *)CONCAT22((char *)s_long_knife_50ae_43f6 + 8,
                                  (byte *)(*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8
                                                   + 6) * 0xb + 0x40cc));
LAB_1d01_116b:
      uVar4 = (uint)*local_14;
    }
    else if (*(int *)(local_8 + 0x12) == 0xfa) {
      uVar4 = (uint)DAT_50ae_40e2;
    }
    else {
LAB_1d01_10b9:
      uVar4 = *(uint *)(local_8 + 0x12);
    }
  }
  else {
    iVar3 = FUN_174e_0573(0x3a);
    uVar4 = iVar3 + 0x40;
  }
  return uVar4;
}

