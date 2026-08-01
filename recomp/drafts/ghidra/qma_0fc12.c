/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_0792 at 1f48:0792
 * Census entries: 1758:0792
 */


int __cdecl16far FUN_1f48_0792(int *param_1,int *param_2)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  int local_a;
  int local_8;
  
  uVar6 = 0x4fe3;
  iVar4 = 2;
  do {
    iVar1 = FUN_174e_0573(3,uVar6);
    iVar5 = (2 - iVar1) + *param_1;
    iVar1 = FUN_174e_0573(3);
    local_a = (2 - iVar1) + *param_2;
    iVar1 = FUN_174e_2374(iVar5,local_a);
  } while (iVar1 == 0);
  do {
    local_8 = 0;
    while( true ) {
      uVar6 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar3 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + iVar5 * 400 + local_a * 8) * 4);
      iVar1 = piVar3[1];
      iVar2 = *piVar3;
      if ((iVar1 != 0 || iVar2 != 0) || (0xf < iVar4)) {
        if (iVar2 == 0 && iVar1 == 0) {
          iVar2 = 0;
        }
        return iVar2;
      }
      if (0xf < local_8) break;
      do {
        iVar1 = FUN_174e_0573(iVar4 * 2 + -1);
        iVar5 = (iVar4 - iVar1) + *param_1;
        iVar1 = FUN_174e_0573(iVar4 * 2 + -1);
        local_a = (iVar4 - iVar1) + *param_2;
        iVar1 = FUN_174e_2374(iVar5,local_a);
      } while (iVar1 == 0);
      local_8 = local_8 + 1;
    }
    iVar4 = iVar4 + 2;
  } while( true );
}

