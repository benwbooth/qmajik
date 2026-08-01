/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_000d at 1d01:000d
 * Census entries: 1511:000D
 */


undefined2 __cdecl16far FUN_1d01_000d(int param_1,int param_2,int param_3)

{
  undefined4 *puVar1;
  int iVar2;
  char *pcVar3;
  undefined2 uVar4;
  undefined4 *local_6;
  char *pcStack_4;
  
  iVar2 = FUN_174e_2374(param_1,param_2,0x4fe3);
  if (iVar2 != 0) {
    uVar4 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    iVar2 = (int)DAT_5057_0108;
    if (*(int *)(iVar2 + param_1 * 400 + param_2 * 8 + 6) != 8) {
      if (*(int *)(iVar2 + param_1 * 400 + param_2 * 8 + 6) == 3) {
        *(undefined2 *)(iVar2 + param_1 * 400 + param_2 * 8 + 6) = 6;
      }
      if ((param_3 < 0x29) || (iVar2 = FUN_174e_0573(0x14), 0xf < iVar2)) {
        pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
        puVar1 = (undefined4 *)
                 *(undefined4 *)
                  ((int)DAT_50ac_000a +
                  *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
        while( true ) {
          local_6 = (undefined4 *)puVar1;
          pcStack_4 = (char *)((ulong)puVar1 >> 0x10);
          if (local_6 == (undefined4 *)0x0 && pcStack_4 == (char *)0x0) break;
          if ((*(char *)((int)local_6 + 0x13) == '\t') && (*(char *)((int)local_6 + 0x12) == '\x04')
             ) {
            return 0;
          }
          puVar1 = (undefined4 *)*puVar1;
        }
        if (param_3 < 6) {
          iVar2 = FUN_174e_0573(0x14);
          if (iVar2 < 0xf) {
            local_6 = (undefined4 *)FUN_1d01_17b6(9,4,0xffff,param_3,0xffff,0);
            pcStack_4 = pcVar3;
          }
          else {
            local_6 = (undefined4 *)FUN_1d01_17b6(9,4,0xffff,param_3,0xffff,2);
            pcStack_4 = pcVar3;
          }
        }
        else {
          local_6 = (undefined4 *)FUN_1d01_17b6(9,4,0xffff,param_3,0xffff,0xffff);
          pcStack_4 = pcVar3;
        }
        if (local_6 != (undefined4 *)0x0 || pcStack_4 != (char *)0x0) {
          FUN_1af5_1e4d(param_1,param_2,local_6,pcStack_4);
        }
      }
    }
  }
  return 0;
}

