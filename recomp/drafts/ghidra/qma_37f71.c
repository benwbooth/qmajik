/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_1d21 at 4625:1d21
 * Census entries: 3E35:1D21
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_4625_1d21(void)

{
  ulong uVar1;
  ulong uVar2;
  ulong uVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  
  if (DAT_6194_0971 == 2) {
    FUN_1000_0f28(4,0x4fe3);
    DAT_6194_000c = 0x3c;
    DAT_6194_0128 = 0x12;
    DAT_6194_012c = 0x30;
    FUN_1000_17ab(0,2);
    FUN_1000_19b0(1,1,1,1);
    FUN_1000_17ec(0,0,0);
    FUN_1000_19b0(DAT_6194_0128,DAT_6194_012c,DAT_6194_012a,DAT_6194_012e);
    iVar4 = FUN_1000_19fa(0xd32,0x6194);
    DAT_6194_09a3 = iVar4 + 1;
    iVar4 = FUN_1000_217d(0x9f6,0x6194);
    DAT_6194_098b = iVar4 + 1;
    DAT_6194_09a9 = DAT_6194_09a3;
    uVar5 = (undefined2)_DAT_5057_0110;
    uVar1 = (ulong)_DAT_5057_0110 >> 0x10;
    _DAT_5057_0110 = CONCAT22(DAT_6194_0991,DAT_6194_098f);
    uVar6 = (undefined2)_DAT_5057_0100;
    uVar2 = (ulong)_DAT_5057_0100 >> 0x10;
    _DAT_5057_0100 = CONCAT22(DAT_6194_0126,DAT_6194_0124);
    uVar7 = (undefined2)_DAT_5057_0104;
    uVar3 = (ulong)_DAT_5057_0104 >> 0x10;
    _DAT_5057_0104 = CONCAT22(DAT_6194_096f,DAT_6194_096d);
    DAT_6194_098d = 0x1e;
    DAT_6194_09ab = 0x35;
    DAT_6194_0124 = uVar6;
    DAT_6194_0126 = (int)uVar2;
    DAT_6194_096d = uVar7;
    DAT_6194_096f = (int)uVar3;
    DAT_6194_098f = uVar5;
    DAT_6194_0991 = (int)uVar1;
    DAT_6194_0993 = DAT_6194_098b;
    FUN_4625_0f4d();
  }
  return 0;
}

