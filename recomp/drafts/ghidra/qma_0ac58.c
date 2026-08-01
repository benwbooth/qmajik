/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_3778 at 174e:3778
 * Census entries: 0F5E:3778
 */


undefined2 __cdecl16far FUN_174e_3778(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  FUN_174e_22e6(0x4fe3);
  for (iVar3 = 0; iVar3 < 4; iVar3 = iVar3 + 1) {
    for (iVar2 = 0; iVar2 < 9; iVar2 = iVar2 + 1) {
      iVar1 = FUN_174e_0573(10);
      if ((iVar1 < 6) && (iVar2 < 8)) {
        FUN_174e_3459(iVar2 * 10 + 5,iVar3 * 10 + 5);
        iVar1 = FUN_174e_0573(0x14);
        if (iVar1 < 8) {
          FUN_174e_35f5(iVar2 * 10 + 7,iVar3 * 10 + 7);
          iVar1 = FUN_174e_0573(0x14);
          if (iVar1 < 0xd) {
            FUN_174e_35f5((iVar2 + 1) * 10 + 7,iVar3 * 10 + 7);
          }
        }
        iVar2 = iVar2 + 1;
      }
      else {
        iVar1 = FUN_174e_0573(0x14);
        if (iVar1 < 0x10) {
          FUN_174e_32bd(iVar2 * 10 + 5,iVar3 * 10 + 5);
        }
        iVar1 = FUN_174e_0573(0x14);
        if (iVar1 < 8) {
          FUN_174e_35f5(iVar2 * 10 + 7,iVar3 * 10 + 7);
        }
      }
    }
  }
  FUN_174e_220a();
  return 0;
}

