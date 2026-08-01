/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1b6a at 1af5:1b6a
 * Census entries: 1305:1B6A
 */


undefined2 __cdecl16far FUN_1af5_1b6a(int param_1,int param_2)

{
  undefined4 *puVar1;
  uint uVar2;
  char *pcVar3;
  int iVar4;
  undefined2 uVar5;
  int iVar6;
  undefined2 uVar7;
  undefined4 *local_a;
  int iStack_8;
  
  uVar7 = 0x4fe3;
  if ((((0 < param_1) && (param_1 < 100)) && (0 < param_2)) && (param_2 < 0x32)) {
    uVar5 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    iVar4 = (int)DAT_5057_0108;
    if (((*(int *)(iVar4 + param_1 * 400 + param_2 * 8 + 6) != 3) &&
        (*(int *)(iVar4 + param_1 * 400 + param_2 * 8 + 6) != 8)) &&
       (*(int *)(iVar4 + param_1 * 400 + param_2 * 8 + 2) == 0)) {
      if (*(int *)(iVar4 + param_1 * 400 + param_2 * 8) != 0) {
        pcVar3 = (char *)s_broad_sword_50ae_43a2 + 5;
        puVar1 = (undefined4 *)
                 *(undefined4 *)
                  ((int)DAT_50ac_000a + *(int *)(iVar4 + param_1 * 400 + param_2 * 8) * 4);
        while( true ) {
          local_a = (undefined4 *)puVar1;
          iStack_8 = (int)((ulong)puVar1 >> 0x10);
          if (local_a == (undefined4 *)0x0 && iStack_8 == 0) break;
          iVar6 = (int)((ulong)local_a[5] >> 0x10);
          iVar4 = (int)local_a[5];
          if (iVar4 != 0 || iVar6 != 0) {
            uVar2 = FUN_141d_2648(iVar4,iVar6,0x45c,uVar7);
            pcVar3 = (char *)((uint)pcVar3 | uVar2);
            if (pcVar3 != (char *)0x0) {
              return 0;
            }
          }
          puVar1 = (undefined4 *)*puVar1;
        }
      }
      return 1;
    }
  }
  return 0;
}

