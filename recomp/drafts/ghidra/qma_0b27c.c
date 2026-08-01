/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_032c at 1af5:032c
 * Census entries: 1305:032C
 */


undefined2 __cdecl16far FUN_1af5_032c(int param_1,int param_2,int *param_3)

{
  byte *pbVar1;
  undefined4 uVar2;
  int *piVar3;
  int iVar4;
  undefined2 *puVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined4 local_a;
  
  if ((int *)param_3 != (int *)0x0 || param_3._2_2_ != 0) {
    pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    uVar7 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
    if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) == 0) {
      for (iVar6 = 1;
          (uVar8 = (undefined2)((ulong)DAT_50ac_000a >> 0x10),
          piVar3 = (int *)((int)DAT_50ac_000a + iVar6 * 4), *piVar3 != 0 || piVar3[1] != 0 &&
          (iVar6 < 299)); iVar6 = iVar6 + 1) {
      }
      if (iVar6 < 299) {
        *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) = iVar6;
        uVar7 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
        puVar5 = (undefined2 *)((int)DAT_50ac_000a + iVar6 * 4);
        puVar5[1] = param_3._2_2_;
        *puVar5 = (int *)param_3;
        local_a = param_3;
        while( true ) {
          if ((int *)local_a == (int *)0x0 && local_a._2_2_ == 0) break;
          *(undefined1 *)((int)(int *)local_a + 0xd) = (undefined1)param_1;
          *(undefined1 *)((int *)local_a + 7) = (undefined1)param_2;
          local_a = *(int **)local_a;
        }
      }
      else {
        FUN_174e_061e(0x1af5,DAT_509f_0026,DAT_509f_0028,0x4fe3);
      }
    }
    else {
      *(undefined1 *)((int)(int *)param_3 + 0xd) = (undefined1)param_1;
      *(undefined1 *)((int *)param_3 + 7) = (undefined1)param_2;
      local_a = param_3;
      while( true ) {
        uVar7 = (undefined2)((ulong)local_a >> 0x10);
        piVar3 = (int *)local_a;
        if (*local_a == 0 && piVar3[1] == 0) break;
        local_a = *(int **)local_a;
        uVar7 = (undefined2)((ulong)local_a >> 0x10);
        *(undefined1 *)((int)(int *)local_a + 0xd) = (undefined1)param_1;
        *(undefined1 *)((int *)local_a + 7) = (undefined1)param_2;
      }
      uVar8 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      uVar9 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      uVar2 = *(undefined4 *)
               ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4)
      ;
      iVar4 = (int)uVar2;
      iVar6 = (int)((ulong)uVar2 >> 0x10);
      puVar5 = (undefined2 *)
               ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4)
      ;
      puVar5[1] = param_3._2_2_;
      *puVar5 = (int *)param_3;
      piVar3[1] = iVar6;
      *local_a = iVar4;
      *(undefined2 *)(iVar4 + 6) = uVar7;
      *(undefined2 *)(iVar4 + 4) = piVar3;
    }
    FUN_141d_3223((int *)param_3,param_3._2_2_,0x3f0);
  }
  return 0;
}

