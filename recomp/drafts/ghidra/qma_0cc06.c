/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1cb6 at 1af5:1cb6
 * Census entries: 1305:1CB6
 */


undefined2 __cdecl16far FUN_1af5_1cb6(int param_1,int param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  char *pcVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined4 *local_a;
  int iStack_8;
  
  uVar7 = 0x4fe3;
  if ((((0 < param_1) && (param_1 < 100)) && (0 < param_2)) && (param_2 < 0x32)) {
    uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    iVar4 = (int)DAT_5057_0108;
    if ((*(int *)(iVar4 + param_1 * 400 + param_2 * 8 + 6) != 3) &&
       (*(int *)(iVar4 + param_1 * 400 + param_2 * 8 + 6) != 8)) {
      if (*(int *)(iVar4 + param_1 * 400 + param_2 * 8) != 0) {
        pcVar3 = (char *)s_broad_sword_50ae_43a2 + 5;
        puVar1 = (undefined4 *)
                 *(undefined4 *)
                  ((int)DAT_50ac_000a + *(int *)(iVar4 + param_1 * 400 + param_2 * 8) * 4);
        while( true ) {
          local_a = (undefined4 *)puVar1;
          iStack_8 = (int)((ulong)puVar1 >> 0x10);
          if (local_a == (undefined4 *)0x0 && iStack_8 == 0) break;
          iVar4 = FUN_141d_2648(*(undefined2 *)(local_a + 5),*(undefined2 *)((int)local_a + 0x16),
                                0x45c,uVar7);
          if (pcVar3 != (char *)0x0 || iVar4 != 0) {
            return 0;
          }
          puVar1 = (undefined4 *)*puVar1;
          pcVar3 = (char *)0x0;
        }
      }
      uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) != 0) {
        pcVar3 = (char *)s_broad_sword_50ae_43a2 + 5;
        uVar2 = *(undefined4 *)
                 ((int)DAT_50ac_0012 +
                 *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
        iVar5 = (int)uVar2;
        iVar4 = (int)((ulong)uVar2 >> 0x10);
        if ((iVar5 != 0 || iVar4 != 0) &&
           (iVar4 = FUN_141d_2648(iVar5,iVar4,0x45c,uVar7), pcVar3 != (char *)0x0 || iVar4 != 0)) {
          return 0;
        }
      }
      return 1;
    }
  }
  return 0;
}

