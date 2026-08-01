/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1e4d at 1af5:1e4d
 * Census entries: 1305:1E4D
 */


undefined2 __cdecl16far FUN_1af5_1e4d(int param_1,int param_2,undefined4 param_3)

{
  undefined4 *puVar1;
  bool bVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint *puVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  int local_a;
  int local_8;
  undefined4 local_6;
  
  uVar9 = 0x4fe3;
  if ((int)param_3 != 0 || param_3._2_2_ != 0) {
    if ((param_1 == 0) || (param_2 == 0)) {
      do {
        do {
          do {
            local_a = FUN_174e_0573(99,uVar9);
            local_8 = FUN_174e_0573(0x31);
            bVar2 = false;
            iVar3 = FUN_174e_2374(local_a,local_8);
          } while (iVar3 == 0);
          uVar7 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
        } while (*(int *)((int)DAT_5057_0108 + local_a * 400 + local_8 * 8 + 6) != 2);
        uVar8 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
        puVar6 = (uint *)((int)DAT_50ac_000a +
                         *(int *)((int)DAT_5057_0108 + local_a * 400 + local_8 * 8) * 4);
        uVar5 = puVar6[1];
        puVar1 = (undefined4 *)*puVar6;
        local_6 = (undefined4 *)CONCAT22(uVar5,puVar1);
        uVar5 = uVar5 | (uint)puVar1;
        if (uVar5 != 0) {
          while( true ) {
            if ((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) break;
            uVar4 = FUN_141d_2648(*(undefined2 *)((undefined4 *)local_6 + 5),
                                  *(undefined2 *)((int)(undefined4 *)local_6 + 0x16),0x45c);
            uVar5 = uVar5 | uVar4;
            if (uVar5 != 0) {
              bVar2 = true;
            }
            local_6 = (undefined4 *)*local_6;
          }
        }
      } while (bVar2);
    }
    else {
      local_a = param_1;
      local_8 = param_2;
    }
    *(undefined1 *)((int)param_3 + 0xd) = (undefined1)local_a;
    *(undefined1 *)((int)param_3 + 0xe) = (undefined1)local_8;
    FUN_1af5_032c(local_a,local_8,(int)param_3,param_3._2_2_);
  }
  return 0;
}

