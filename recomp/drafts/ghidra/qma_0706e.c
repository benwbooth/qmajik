/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_2e9e at 141d:2e9e
 * Census entries: 0C2D:2E9E
 */


undefined2 __cdecl16far FUN_141d_2e9e(int param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  int *piVar5;
  undefined2 uVar6;
  undefined4 *local_a;
  int iStack_8;
  
  uVar3 = 0x141d;
  uVar6 = 0x4fe3;
  puVar1 = DAT_5057_0131;
  do {
    do {
      local_a = (undefined4 *)puVar1;
      iStack_8 = (int)((ulong)puVar1 >> 0x10);
      if (local_a == (undefined4 *)0x0 && iStack_8 == 0) {
        return 0;
      }
      puVar1 = (undefined4 *)*puVar1;
    } while (*(int *)(local_a + 2) != param_1);
    if (*(int *)(local_a + 3) == 0) {
      FUN_174e_061e(uVar3,0x47b,(char *)s_broad_sword_50ae_43a2 + 5,uVar6);
    }
    iVar2 = FUN_141d_2991(local_a,iStack_8);
    iVar4 = 10;
    piVar5 = (int *)0x2f0c;
    do {
      uVar3 = 0x1000;
      if (iVar2 == *piVar5) {
                    /* WARNING: Could not recover jumptable at 0x000170d8. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        uVar3 = (*(code *)piVar5[10])();
        return uVar3;
      }
      piVar5 = piVar5 + 1;
      iVar4 = iVar4 + -1;
    } while (iVar4 != 0);
    if ((iVar2 == 0) && (*(int *)((int)local_a + 10) != 0)) {
      *(int *)(local_a + 2) = *(int *)((int)local_a + 10) + param_1;
    }
    else {
      FUN_141d_286c(0x131,(char *)s_broad_sword_50ae_43a2 + 5,local_a,iStack_8);
    }
  } while( true );
}

