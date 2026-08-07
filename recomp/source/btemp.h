#ifndef QMAJIK_BESTIARY_TEMPLATES_DATA_H
#define QMAJIK_BESTIARY_TEMPLATES_DATA_H

/* The 247 fifty-byte creature templates, in original link order. */
        /* Creature template: 14068_dracolizard. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14068_dracolizard,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAG_LIZARD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                5, /* dice faces */
                5, /* base hit points */
                3L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                3, /* minimum level */
                8, /* movement pace */
                6, /* strength */
                6, /* intelligence */
                15, /* agility */
                6, /* wisdom */
                6, /* constitution */
                6, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                5, /* base armour */
                110, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14080_dracobat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14080_dracobat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAG_BAT),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                3L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'b', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                4, /* movement pace */
                6, /* strength */
                6, /* intelligence */
                20, /* agility */
                6, /* wisdom */
                6, /* constitution */
                6, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                10, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14089_dragon_lizard. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14089_dragon_lizard,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAG_LIZARD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                5, /* dice faces */
                5, /* base hit points */
                150L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                8, /* strength */
                6, /* intelligence */
                15, /* agility */
                6, /* wisdom */
                6, /* constitution */
                6, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                115, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                -16384, /* first class grant table */
                -16384, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14103_dragon_bat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14103_dragon_bat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAG_LIZARD),
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                5, /* base hit points */
                250L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'b', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                6, /* strength */
                6, /* intelligence */
                25, /* agility */
                6, /* wisdom */
                6, /* constitution */
                6, /* charisma */
                25, /* to-hit bonus */
                2, /* damage bonus */
                20, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                -16384, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14114_green_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14114_green_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                5, /* movement pace */
                15, /* strength */
                16, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                16, /* charisma */
                55, /* to-hit bonus */
                10, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                128, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                18, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14127_green_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14127_green_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                1, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                128, /* first class grant table */
                3, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14144_blue_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14144_blue_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                150, /* shield rating */
                12, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                1, /* damage bonus */
                30, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                32, /* first class grant table */
                3, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14160_blue_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14160_blue_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                4000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                150, /* shield rating */
                12, /* minimum level */
                5, /* movement pace */
                15, /* strength */
                16, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                17, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                30, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                32, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14172_red_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14172_red_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                7, /* base hit points */
                1500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                40, /* shield rating */
                15, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16, /* first class grant table */
                3, /* second class grant table */
                0, /* third class grant table */
                16384, /* fourth class grant table */
                2080, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14187_red_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14187_red_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                5, /* movement pace */
                18, /* strength */
                16, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                18, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16400, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -8192, /* fourth class grant table */
                2098, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14198_godzilla. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14198_godzilla,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                13, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                4000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                5, /* movement pace */
                24, /* strength */
                15, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                18, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16400, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                96, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14207_black_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14207_black_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                7, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                19, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                45, /* base armour */
                130, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                768, /* first class grant table */
                3, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14224_black_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14224_black_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                19, /* minimum level */
                5, /* movement pace */
                18, /* strength */
                14, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                18, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                45, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                768, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24572, /* fourth class grant table */
                848, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14237_white_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14237_white_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                40, /* shield rating */
                19, /* minimum level */
                8, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                50, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                384, /* first class grant table */
                3, /* second class grant table */
                0, /* third class grant table */
                2, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14254_white_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14254_white_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                9, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                8000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                19, /* minimum level */
                4, /* movement pace */
                18, /* strength */
                20, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                20, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                50, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                384, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24574, /* fourth class grant table */
                80, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14267_silver_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14267_silver_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                9, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                4000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                40, /* shield rating */
                20, /* minimum level */
                8, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                3, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14285_silver_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14285_silver_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                4, /* movement pace */
                20, /* strength */
                22, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                10, /* constitution */
                22, /* charisma */
                85, /* to-hit bonus */
                20, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                -16381, /* second class grant table */
                10, /* third class grant table */
                -24576, /* fourth class grant table */
                304, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14299_nazgul_mount. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14299_nazgul_mount,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                24, /* minimum level */
                4, /* movement pace */
                24, /* strength */
                20, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                85, /* to-hit bonus */
                15, /* damage bonus */
                60, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                18252, /* first class grant table */
                -16381, /* second class grant table */
                8, /* third class grant table */
                -24572, /* fourth class grant table */
                496, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14312_gold_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14312_gold_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                60, /* armour rating */
                40, /* shield rating */
                25, /* minimum level */
                4, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                60, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                3, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14328_gold_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14328_gold_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                17, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                25, /* minimum level */
                2, /* movement pace */
                22, /* strength */
                25, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                10, /* constitution */
                25, /* charisma */
                85, /* to-hit bonus */
                25, /* damage bonus */
                60, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                -16381, /* second class grant table */
                10, /* third class grant table */
                -24576, /* fourth class grant table */
                496, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
/* Template chunk 0 complete. */
        /* Creature template: 14340_platinum_dragon_egg. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14340_platinum_dragon_egg,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                14, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                12000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'e', /* display glyph */
                70, /* armour rating */
                40, /* shield rating */
                30, /* minimum level */
                2, /* movement pace */
                16, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                20, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                65, /* base armour */
                130, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                3, /* second class grant table */
                8, /* third class grant table */
                2, /* fourth class grant table */
                0, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14360_platinum_dragon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14360_platinum_dragon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                70, /* armour rating */
                120, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                25, /* intelligence */
                30, /* agility */
                15, /* wisdom */
                15, /* constitution */
                25, /* charisma */
                95, /* to-hit bonus */
                30, /* damage bonus */
                65, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                240, /* first class grant table */
                -16381, /* second class grant table */
                10, /* third class grant table */
                -24574, /* fourth class grant table */
                498, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14376_hydra. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14376_hydra,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAGON),
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                32, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'D', /* display glyph */
                70, /* armour rating */
                120, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                25, /* intelligence */
                30, /* agility */
                15, /* wisdom */
                15, /* constitution */
                25, /* charisma */
                95, /* to-hit bonus */
                30, /* damage bonus */
                70, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16624, /* first class grant table */
                -16381, /* second class grant table */
                10, /* third class grant table */
                -24570, /* fourth class grant table */
                496, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14382_orc. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14382_orc,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_HUMANOID),
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                1, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                50, /* armour rating */
                70, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                15, /* strength */
                10, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                10, /* damage bonus */
                5, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15862, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            7, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14386_black_orc. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14386_black_orc,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                7, /* minimum level */
                7, /* movement pace */
                16, /* strength */
                10, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                10, /* damage bonus */
                20, /* base armour */
                130, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                768, /* first class grant table */
                -13822, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14396_white_hand_orc. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14396_white_hand_orc,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                120L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                9, /* minimum level */
                6, /* movement pace */
                16, /* strength */
                10, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                257, /* first class grant table */
                -15870, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14411_giant_orc. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14411_giant_orc,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                6, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                75, /* armour rating */
                120, /* shield rating */
                11, /* minimum level */
                6, /* movement pace */
                19, /* strength */
                10, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                15, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14421_orc_chieften. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14421_orc_chieften,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                3500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                65, /* armour rating */
                120, /* shield rating */
                14, /* minimum level */
                4, /* movement pace */
                16, /* strength */
                16, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                10, /* damage bonus */
                35, /* base armour */
                140, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                2, /* first class grant table */
                -14846, /* second class grant table */
                10, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14434_orc_warlord. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14434_orc_warlord,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                5700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'O', /* display glyph */
                60, /* armour rating */
                130, /* shield rating */
                15, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                19, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                45, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                3, /* first class grant table */
                -14846, /* second class grant table */
                26, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14446_troll. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14446_troll,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                50, /* armour rating */
                70, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15862, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14452_ogre. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14452_ogre,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                6, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                7, /* minimum level */
                7, /* movement pace */
                17, /* strength */
                12, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                12, /* damage bonus */
                35, /* base armour */
                130, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -13822, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14457_wight. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14457_wight,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                120L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                9, /* minimum level */
                5, /* movement pace */
                19, /* strength */
                12, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                10, /* damage bonus */
                40, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -15870, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14463_homunculas. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14463_homunculas,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                120L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                9, /* minimum level */
                5, /* movement pace */
                17, /* strength */
                12, /* intelligence */
                17, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                30, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -15870, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14474_gargoyle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14474_gargoyle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                75, /* armour rating */
                120, /* shield rating */
                12, /* minimum level */
                3, /* movement pace */
                20, /* strength */
                14, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                12, /* damage bonus */
                50, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                264, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14483_juggernaut. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14483_juggernaut,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                65, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                22, /* strength */
                10, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                2080, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14494_clay_golem. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14494_clay_golem,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                22, /* strength */
                10, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                25, /* damage bonus */
                50, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                24, /* third class grant table */
                10272, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14505_iron_golem. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14505_iron_golem,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                25, /* strength */
                10, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                25, /* damage bonus */
                65, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                24, /* third class grant table */
                8192, /* fourth class grant table */
                2144, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14516_stone_golem. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14516_stone_golem,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                26, /* strength */
                11, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                70, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                24, /* third class grant table */
                8192, /* fourth class grant table */
                2144, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14528_basilisk. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14528_basilisk,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                2, /* movement pace */
                18, /* strength */
                11, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                85, /* to-hit bonus */
                15, /* damage bonus */
                30, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                24, /* third class grant table */
                8320, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14537_cockatrice. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14537_cockatrice,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                18, /* strength */
                10, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                24, /* third class grant table */
                8320, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
/* Template chunk 1 complete. */
        /* Creature template: 14548_salamander. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14548_salamander,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                18, /* strength */
                11, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                150, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16400, /* first class grant table */
                -14846, /* second class grant table */
                8, /* third class grant table */
                16384, /* fourth class grant table */
                2080, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14559_gorgon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14559_gorgon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                18, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                60, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                26, /* third class grant table */
                8320, /* fourth class grant table */
                2272, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8196, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14566_medusa. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14566_medusa,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'T', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                25, /* minimum level */
                1, /* movement pace */
                28, /* strength */
                18, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                18, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                65, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                26, /* third class grant table */
                128, /* fourth class grant table */
                2272, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8196, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14573_golblin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14573_golblin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_HUMANOID),
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                50, /* armour rating */
                70, /* shield rating */
                4, /* minimum level */
                7, /* movement pace */
                12, /* strength */
                14, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                30, /* to-hit bonus */
                9, /* damage bonus */
                5, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15862, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14581_black_goblin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14581_black_goblin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                6, /* minimum level */
                7, /* movement pace */
                14, /* strength */
                14, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                13, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                11, /* damage bonus */
                10, /* base armour */
                130, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -13822, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14594_crimson_goblin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14594_crimson_goblin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                400L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                5, /* movement pace */
                14, /* strength */
                14, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                13, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                257, /* first class grant table */
                -15870, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14609_hobgoblin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14609_hobgoblin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                75, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                6, /* movement pace */
                18, /* strength */
                15, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                15, /* constitution */
                10, /* charisma */
                60, /* to-hit bonus */
                15, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14846, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14619_goblin_chieften. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14619_goblin_chieften,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                1500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                65, /* armour rating */
                120, /* shield rating */
                12, /* minimum level */
                4, /* movement pace */
                16, /* strength */
                16, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                15, /* constitution */
                10, /* charisma */
                60, /* to-hit bonus */
                13, /* damage bonus */
                35, /* base armour */
                140, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                2, /* first class grant table */
                -14846, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14635_goblin_mage. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14635_goblin_mage,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                6700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                10, /* strength */
                19, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                30, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -14846, /* second class grant table */
                10, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14647_goblin_king. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14647_goblin_king,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'g', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                2, /* movement pace */
                14, /* strength */
                16, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                16, /* constitution */
                10, /* charisma */
                60, /* to-hit bonus */
                15, /* damage bonus */
                45, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -14846, /* second class grant table */
                10, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14659_fairy. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14659_fairy,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                50, /* armour rating */
                70, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                12, /* strength */
                12, /* intelligence */
                17, /* agility */
                10, /* wisdom */
                12, /* constitution */
                10, /* charisma */
                15, /* to-hit bonus */
                2, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                7 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -7414, /* second class grant table */
                0, /* third class grant table */
                -32768, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14665_sprite. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14665_sprite,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                14, /* strength */
                13, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                13, /* constitution */
                10, /* charisma */
                15, /* to-hit bonus */
                3, /* damage bonus */
                10, /* base armour */
                200, /* base stealth */
                7 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -5630, /* second class grant table */
                256, /* third class grant table */
                -32768, /* fourth class grant table */
                528, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14672_brownie. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14672_brownie,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                120L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                5, /* minimum level */
                6, /* movement pace */
                14, /* strength */
                13, /* intelligence */
                19, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                20, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                5 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                257, /* first class grant table */
                -7678, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14680_dryad. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14680_dryad,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                120L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                5, /* minimum level */
                6, /* movement pace */
                14, /* strength */
                14, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                20, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                200, /* base stealth */
                7 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                257, /* first class grant table */
                -7678, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                512, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14686_pixie. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14686_pixie,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                75, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                5, /* movement pace */
                15, /* strength */
                15, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                15, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                1, /* damage bonus */
                25, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -6654, /* second class grant table */
                264, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14692_nymph. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14692_nymph,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                65, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                4, /* movement pace */
                16, /* strength */
                15, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                15, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                5, /* damage bonus */
                35, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                2, /* first class grant table */
                -6654, /* second class grant table */
                776, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14698_hobbit. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14698_hobbit,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                3, /* movement pace */
                24, /* strength */
                15, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                8, /* damage bonus */
                75, /* base armour */
                200, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                544, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14705_dwarf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14705_dwarf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                3, /* movement pace */
                24, /* strength */
                15, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                8, /* damage bonus */
                75, /* base armour */
                200, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                34, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            6, /* traits */
            4096 /* flags */
        },
        /* Creature template: 14711_leprachan. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14711_leprachan,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                3, /* movement pace */
                12, /* strength */
                12, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                55, /* to-hit bonus */
                5, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -7680, /* second class grant table */
                828, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8192, /* traits */
            20480 /* flags */
        },
        /* Creature template: 14721_elf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14721_elf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                2000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                2, /* movement pace */
                16, /* strength */
                18, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                8, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                3 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -6654, /* second class grant table */
                266, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8198, /* traits */
            4096 /* flags */
        },
/* Template chunk 2 complete. */
        /* Creature template: 14725_wood_elf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14725_wood_elf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                2, /* movement pace */
                17, /* strength */
                18, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                9, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                3 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -6654, /* second class grant table */
                266, /* third class grant table */
                0, /* fourth class grant table */
                128, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8198, /* traits */
            4096 /* flags */
        },
        /* Creature template: 14734_dark_elf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14734_dark_elf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                5700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                200, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                18, /* strength */
                18, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                14, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                12, /* damage bonus */
                65, /* base armour */
                150, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -6654, /* second class grant table */
                394, /* third class grant table */
                8192, /* fourth class grant table */
                64, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8198, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14743_high_elf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14743_high_elf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_FAIRY, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                25, /* minimum level */
                1, /* movement pace */
                20, /* strength */
                18, /* intelligence */
                38, /* agility */
                10, /* wisdom */
                16, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                85, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                15, /* first class grant table */
                -6654, /* second class grant table */
                266, /* third class grant table */
                8192, /* fourth class grant table */
                192, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            8198, /* traits */
            0 /* flags */
        },
        /* Creature template: 14752_skeleton. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14752_skeleton,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_UNDEAD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                50L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'U', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                5, /* minimum level */
                5, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                7, /* damage bonus */
                10, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14761_zombie. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14761_zombie,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_UNDEAD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                50L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'U', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                7, /* damage bonus */
                7, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15869, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14768_ghoul. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14768_ghoul,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_UNDEAD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'U', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                7, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                9, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15869, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16388 /* flags */
        },
        /* Creature template: 14774_mummy. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14774_mummy,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_UNDEAD),
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'U', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                7, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                7, /* damage bonus */
                25, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15869, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14780_undead_fighter. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14780_undead_fighter,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                220L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                150, /* shield rating */
                14, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                10, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                13, /* damage bonus */
                55, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                40, /* third class grant table */
                8192, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14795_undead_priest. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14795_undead_priest,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                220L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                14, /* minimum level */
                5, /* movement pace */
                16, /* strength */
                10, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            16388 /* flags */
        },
        /* Creature template: 14809_automaton. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14809_automaton,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'U', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                22, /* strength */
                10, /* intelligence */
                17, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                10, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15870, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                448, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14819_will_o_wisp. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14819_will_o_wisp,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                400L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                4, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                10, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14831_nightmare. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14831_nightmare,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                400L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                4, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15864, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14841_spirit. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14841_spirit,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                12, /* minimum level */
                4, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1, /* first class grant table */
                -15864, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14848_groaning_spirit. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14848_groaning_spirit,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_GROAN, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                12, /* minimum level */
                3, /* movement pace */
                17, /* strength */
                10, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1, /* first class grant table */
                -15864, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14864_poltergeist. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14864_poltergeist,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_GROAN, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                12, /* minimum level */
                3, /* movement pace */
                18, /* strength */
                10, /* intelligence */
                24, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                20, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15864, /* second class grant table */
                568, /* third class grant table */
                4352, /* fourth class grant table */
                2529, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14876_revenge_spirit. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14876_revenge_spirit,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                150, /* shield rating */
                15, /* minimum level */
                2, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                25, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -11768, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20481 /* flags */
        },
        /* Creature template: 14891_ghost. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14891_ghost,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                15000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                17, /* minimum level */
                1, /* movement pace */
                18, /* strength */
                10, /* intelligence */
                28, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                35, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -11768, /* second class grant table */
                56, /* third class grant table */
                4096, /* fourth class grant table */
                2529, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20485 /* flags */
        },
        /* Creature template: 14897_banshee. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14897_banshee,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                17500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_SPIRIT, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                22, /* strength */
                10, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                2, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -3576, /* second class grant table */
                56, /* third class grant table */
                4352, /* fourth class grant table */
                2529, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            20485 /* flags */
        },
        /* Creature template: 14905_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14905_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                110, /* shield rating */
                10, /* minimum level */
                7, /* movement pace */
                13, /* strength */
                15, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                11, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1355, /* first class grant table */
                -15872, /* second class grant table */
                10, /* third class grant table */
                8192, /* fourth class grant table */
                2336, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28673 /* flags */
        },
        /* Creature template: 14910_knight_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14910_knight_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                110, /* shield rating */
                13, /* minimum level */
                4, /* movement pace */
                14, /* strength */
                16, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                13, /* damage bonus */
                45, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17740, /* first class grant table */
                -15871, /* second class grant table */
                30, /* third class grant table */
                8192, /* fourth class grant table */
                2848, /* fifth class grant table */
                1026 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28672 /* flags */
        },
/* Template chunk 3 complete. */
        /* Creature template: 14922_prince_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14922_prince_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                110, /* shield rating */
                15, /* minimum level */
                3, /* movement pace */
                15, /* strength */
                17, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                160, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15871, /* second class grant table */
                30, /* third class grant table */
                8192, /* fourth class grant table */
                2912, /* fifth class grant table */
                1042 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28673 /* flags */
        },
        /* Creature template: 14934_king_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14934_king_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                12000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                20, /* minimum level */
                2, /* movement pace */
                18, /* strength */
                17, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                18255, /* first class grant table */
                -15871, /* second class grant table */
                30, /* third class grant table */
                8192, /* fourth class grant table */
                2912, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28679 /* flags */
        },
        /* Creature template: 14944_emperor_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14944_emperor_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                18000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                110, /* shield rating */
                25, /* minimum level */
                1, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                85, /* to-hit bonus */
                25, /* damage bonus */
                75, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                18255, /* first class grant table */
                -15872, /* second class grant table */
                30, /* third class grant table */
                8192, /* fourth class grant table */
                3040, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28679 /* flags */
        },
        /* Creature template: 14957_ancient_lich. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14957_ancient_lich,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'L', /* display glyph */
                60, /* armour rating */
                110, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                20, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                95, /* to-hit bonus */
                25, /* damage bonus */
                85, /* base armour */
                240, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                18255, /* first class grant table */
                -15872, /* second class grant table */
                30, /* third class grant table */
                8192, /* fourth class grant table */
                3040, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            28679 /* flags */
        },
        /* Creature template: 14970_gnome. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14970_gnome,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_HUMANOID),
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                40L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                7, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                40, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                32, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14976_psychic_leech. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14976_psychic_leech,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                18, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                10, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                30, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1355, /* first class grant table */
                576, /* second class grant table */
                40, /* third class grant table */
                0, /* fourth class grant table */
                6176, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32767 /* flags */
        },
        /* Creature template: 14990_demon_dog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14990_demon_dog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                20, /* minimum level */
                7, /* movement pace */
                15, /* strength */
                10, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                40, /* to-hit bonus */
                15, /* damage bonus */
                30, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                331, /* first class grant table */
                -15808, /* second class grant table */
                40, /* third class grant table */
                8192, /* fourth class grant table */
                6176, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32767 /* flags */
        },
        /* Creature template: 15000_demon_child. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15000_demon_child,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                25, /* minimum level */
                4, /* movement pace */
                17, /* strength */
                16, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                20, /* damage bonus */
                35, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17740, /* first class grant table */
                -15743, /* second class grant table */
                60, /* third class grant table */
                8192, /* fourth class grant table */
                7008, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32764, /* traits */
            -32768 /* flags */
        },
        /* Creature template: 15012_imp. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15012_imp,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                12000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEMON, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                25, /* minimum level */
                1, /* movement pace */
                15, /* strength */
                16, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                15, /* damage bonus */
                40, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16716, /* first class grant table */
                -15871, /* second class grant table */
                60, /* third class grant table */
                -24576, /* fourth class grant table */
                7024, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32764, /* traits */
            -32768 /* flags */
        },
        /* Creature template: 15016_succubus. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15016_succubus,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                18000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                28, /* minimum level */
                4, /* movement pace */
                23, /* strength */
                23, /* intelligence */
                25, /* agility */
                14, /* wisdom */
                14, /* constitution */
                14, /* charisma */
                80, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                150, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15743, /* second class grant table */
                -32578, /* third class grant table */
                832, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32763 /* flags */
        },
        /* Creature template: 15025_azithoth. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15025_azithoth,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                28, /* minimum level */
                3, /* movement pace */
                23, /* strength */
                27, /* intelligence */
                30, /* agility */
                14, /* wisdom */
                14, /* constitution */
                14, /* charisma */
                45, /* to-hit bonus */
                35, /* damage bonus */
                65, /* base armour */
                150, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15743, /* second class grant table */
                -32578, /* third class grant table */
                832, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32763 /* flags */
        },
        /* Creature template: 15034_baalzebub. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15034_baalzebub,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                22000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                29, /* minimum level */
                2, /* movement pace */
                26, /* strength */
                27, /* intelligence */
                35, /* agility */
                14, /* wisdom */
                14, /* constitution */
                14, /* charisma */
                100, /* to-hit bonus */
                45, /* damage bonus */
                75, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15743, /* second class grant table */
                -32577, /* third class grant table */
                832, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32763 /* flags */
        },
        /* Creature template: 15044_shub_niggurath. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15044_shub_niggurath,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                22000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEMON, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                29, /* minimum level */
                3, /* movement pace */
                26, /* strength */
                27, /* intelligence */
                35, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                100, /* to-hit bonus */
                45, /* damage bonus */
                85, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15743, /* second class grant table */
                -32705, /* third class grant table */
                2880, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32763 /* flags */
        },
        /* Creature template: 15059_ythoth. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15059_ythoth,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                22000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                29, /* minimum level */
                2, /* movement pace */
                28, /* strength */
                28, /* intelligence */
                40, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                100, /* to-hit bonus */
                45, /* damage bonus */
                85, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15744, /* second class grant table */
                -32577, /* third class grant table */
                832, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32763 /* flags */
        },
        /* Creature template: 15066_balrog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15066_balrog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                45, /* base hit points */
                22000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEMON, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                29, /* minimum level */
                1, /* movement pace */
                28, /* strength */
                29, /* intelligence */
                40, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                100, /* to-hit bonus */
                45, /* damage bonus */
                100, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15744, /* second class grant table */
                -32193, /* third class grant table */
                -31936, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32761 /* flags */
        },
        /* Creature template: 15073_high_daemon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15073_high_daemon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                50, /* base hit points */
                27500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                28, /* strength */
                30, /* intelligence */
                45, /* agility */
                14, /* wisdom */
                14, /* constitution */
                14, /* charisma */
                100, /* to-hit bonus */
                55, /* damage bonus */
                100, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15744, /* second class grant table */
                -32065, /* third class grant table */
                832, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32761 /* flags */
        },
        /* Creature template: 15085_cthulhu. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15085_cthulhu,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                28000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEMON, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                28, /* strength */
                30, /* intelligence */
                45, /* agility */
                14, /* wisdom */
                14, /* constitution */
                14, /* charisma */
                100, /* to-hit bonus */
                45, /* damage bonus */
                100, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15744, /* second class grant table */
                -32705, /* third class grant table */
                -29888, /* fourth class grant table */
                7152, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            -32761 /* flags */
        },
        /* Creature template: 15093_little_devil. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15093_little_devil,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                50L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEVIL, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                40, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                140, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                32, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15106_grubs. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15106_grubs,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                18, /* minimum level */
                7, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                140, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1355, /* first class grant table */
                576, /* second class grant table */
                40, /* third class grant table */
                2048, /* fourth class grant table */
                6176, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16385 /* flags */
        },
        /* Creature template: 15112_minor_devil. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15112_minor_devil,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEVIL, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                20, /* minimum level */
                4, /* movement pace */
                15, /* strength */
                13, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                20, /* base armour */
                140, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1355, /* first class grant table */
                -15872, /* second class grant table */
                40, /* third class grant table */
                0, /* fourth class grant table */
                6176, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16389 /* flags */
        },
/* Template chunk 4 complete. */
        /* Creature template: 15124_soul_eater. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15124_soul_eater,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                4000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_DEVIL, /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                22, /* minimum level */
                3, /* movement pace */
                15, /* strength */
                16, /* intelligence */
                18, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                45, /* to-hit bonus */
                25, /* damage bonus */
                35, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17740, /* first class grant table */
                -15871, /* second class grant table */
                60, /* third class grant table */
                8192, /* fourth class grant table */
                6688, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16388 /* flags */
        },
        /* Creature template: 15135_lesser_devil. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15135_lesser_devil,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                7000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                25, /* minimum level */
                3, /* movement pace */
                15, /* strength */
                17, /* intelligence */
                20, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                45, /* to-hit bonus */
                25, /* damage bonus */
                40, /* base armour */
                160, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15871, /* second class grant table */
                188, /* third class grant table */
                0, /* fourth class grant table */
                7008, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            24581 /* flags */
        },
        /* Creature template: 15148_archdevil. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15148_archdevil,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                28, /* minimum level */
                2, /* movement pace */
                20, /* strength */
                17, /* intelligence */
                22, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                100, /* to-hit bonus */
                25, /* damage bonus */
                50, /* base armour */
                180, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15839, /* second class grant table */
                190, /* third class grant table */
                512, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            24581 /* flags */
        },
        /* Creature template: 15158_high_devil. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15158_high_devil,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                23000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                29, /* minimum level */
                2, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                100, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15840, /* second class grant table */
                190, /* third class grant table */
                512, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            24581 /* flags */
        },
        /* Creature template: 15169_tiamat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15169_tiamat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                22, /* strength */
                20, /* intelligence */
                30, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                100, /* to-hit bonus */
                25, /* damage bonus */
                65, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15840, /* second class grant table */
                702, /* third class grant table */
                512, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32764, /* traits */
            24581 /* flags */
        },
        /* Creature template: 15176_azimonious. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15176_azimonious,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                20, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                25, /* intelligence */
                30, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                100, /* to-hit bonus */
                25, /* damage bonus */
                75, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17743, /* first class grant table */
                -15840, /* second class grant table */
                702, /* third class grant table */
                512, /* fourth class grant table */
                7136, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32764, /* traits */
            24581 /* flags */
        },
        /* Creature template: 15188_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15188_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                10, /* minimum level */
                7, /* movement pace */
                13, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                323, /* first class grant table */
                25088, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15195_spectre. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15195_spectre,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                16, /* base hit points */
                4000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                11, /* minimum level */
                7, /* movement pace */
                14, /* strength */
                14, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                7, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                323, /* first class grant table */
                25088, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15203_black_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15203_black_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                16, /* base hit points */
                6000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                12, /* minimum level */
                5, /* movement pace */
                14, /* strength */
                15, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                10, /* damage bonus */
                45, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                840, /* first class grant table */
                -15871, /* second class grant table */
                40, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15216_white_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15216_white_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                16, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                12, /* minimum level */
                5, /* movement pace */
                16, /* strength */
                15, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                13, /* damage bonus */
                45, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                328, /* first class grant table */
                -15871, /* second class grant table */
                40, /* third class grant table */
                8192, /* fourth class grant table */
                512, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20481 /* flags */
        },
        /* Creature template: 15229_slayer_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15229_slayer_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                15000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                4, /* movement pace */
                20, /* strength */
                16, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                70, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                175, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17231, /* first class grant table */
                -15871, /* second class grant table */
                62, /* third class grant table */
                8192, /* fourth class grant table */
                2848, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15243_high_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15243_high_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                16, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                19000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                150, /* shield rating */
                23, /* minimum level */
                3, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                50, /* to-hit bonus */
                15, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17231, /* first class grant table */
                -15872, /* second class grant table */
                62, /* third class grant table */
                8192, /* fourth class grant table */
                2848, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20481 /* flags */
        },
        /* Creature template: 15255_exaulted_wraith. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15255_exaulted_wraith,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                170, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                20, /* damage bonus */
                75, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17231, /* first class grant table */
                -15872, /* second class grant table */
                62, /* third class grant table */
                8192, /* fourth class grant table */
                2848, /* fifth class grant table */
                1264 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15271_death. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15271_death,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'W', /* display glyph */
                60, /* armour rating */
                170, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                25, /* intelligence */
                45, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                100, /* to-hit bonus */
                20, /* damage bonus */
                95, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17231, /* first class grant table */
                -15872, /* second class grant table */
                62, /* third class grant table */
                8192, /* fourth class grant table */
                2848, /* fifth class grant table */
                1264 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            20480 /* flags */
        },
        /* Creature template: 15277_vampire_bat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15277_vampire_bat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                2L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'b', /* display glyph */
                10, /* armour rating */
                75, /* shield rating */
                4, /* minimum level */
                4, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                3, /* damage bonus */
                10, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                208, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15289_vampire_wolf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15289_vampire_wolf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                12, /* strength */
                12, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                208, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15302_fledgling_vampire. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15302_fledgling_vampire,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                7, /* minimum level */
                7, /* movement pace */
                16, /* strength */
                14, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                7, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1, /* first class grant table */
                -15870, /* second class grant table */
                384, /* third class grant table */
                8240, /* fourth class grant table */
                4304, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16384, /* traits */
            28673 /* flags */
        },
        /* Creature template: 15320_young_vampire. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15320_young_vampire,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                6, /* movement pace */
                18, /* strength */
                15, /* intelligence */
                17, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                45, /* to-hit bonus */
                9, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1, /* first class grant table */
                25090, /* second class grant table */
                384, /* third class grant table */
                8240, /* fourth class grant table */
                4304, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16384, /* traits */
            28673 /* flags */
        },
        /* Creature template: 15312_vampire. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15312_vampire,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                13, /* minimum level */
                5, /* movement pace */
                23, /* strength */
                16, /* intelligence */
                20, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                55, /* to-hit bonus */
                13, /* damage bonus */
                35, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                1, /* first class grant table */
                -15870, /* second class grant table */
                392, /* third class grant table */
                8240, /* fourth class grant table */
                4304, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16384, /* traits */
            28673 /* flags */
        },
        /* Creature template: 15334_prince_vampire. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15334_prince_vampire,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                18, /* minimum level */
                4, /* movement pace */
                26, /* strength */
                18, /* intelligence */
                22, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                45, /* base armour */
                160, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                3, /* first class grant table */
                -15870, /* second class grant table */
                4520, /* third class grant table */
                8248, /* fourth class grant table */
                6608, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16384, /* traits */
            28673 /* flags */
        },
/* Template chunk 5 complete. */
        /* Creature template: 15349_count_vladimir. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15349_count_vladimir,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                25, /* minimum level */
                2, /* movement pace */
                27, /* strength */
                19, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                55, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                331, /* first class grant table */
                -15870, /* second class grant table */
                4540, /* third class grant table */
                -24520, /* fourth class grant table */
                6608, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16384, /* traits */
            28673 /* flags */
        },
        /* Creature template: 15364_nosferatu. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15364_nosferatu,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                16, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                25000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                30, /* minimum level */
                1, /* movement pace */
                28, /* strength */
                21, /* intelligence */
                28, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                80, /* to-hit bonus */
                25, /* damage bonus */
                65, /* base armour */
                220, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                335, /* first class grant table */
                -15872, /* second class grant table */
                12732, /* third class grant table */
                -24520, /* fourth class grant table */
                6608, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            16388, /* traits */
            28673 /* flags */
        },
        /* Creature template: 15374_midget_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15374_midget_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                7, /* minimum level */
                8, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                10, /* base armour */
                110, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15381_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15381_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                14, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                9, /* minimum level */
                8, /* movement pace */
                19, /* strength */
                10, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                15, /* damage bonus */
                20, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15387_fire_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15387_fire_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                16, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                20, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                15, /* damage bonus */
                25, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                32, /* first class grant table */
                -14845, /* second class grant table */
                0, /* third class grant table */
                24576, /* fourth class grant table */
                2080, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15398_frost_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15398_frost_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                16, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                20, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                20, /* damage bonus */
                35, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                32, /* first class grant table */
                -14845, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                64, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15410_stone_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15410_stone_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                4, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15422_bronze_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15422_bronze_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                4, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15435_earth_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15435_earth_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                6, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                50, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15447_cloud_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15447_cloud_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                6, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                192, /* first class grant table */
                -14845, /* second class grant table */
                4152, /* third class grant table */
                8192, /* fourth class grant table */
                128, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15459_storm_giant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15459_storm_giant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                6, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                60, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                192, /* first class grant table */
                -14845, /* second class grant table */
                56, /* third class grant table */
                8192, /* fourth class grant table */
                192, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15471_cyclops. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15471_cyclops,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'G', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                5, /* movement pace */
                23, /* strength */
                14, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                65, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -14845, /* second class grant table */
                8, /* third class grant table */
                8192, /* fourth class grant table */
                192, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            8192 /* flags */
        },
        /* Creature template: 15479_mold. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15479_mold,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                4, /* dice faces */
                1, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15484_fungus. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15484_fungus,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                5, /* dice faces */
                1, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15491_slime_mold. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15491_slime_mold,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15502_mushroom. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15502_mushroom,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                2, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15511_red_lichen. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15511_red_lichen,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                2, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                16384, /* fourth class grant table */
                32, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15522_moss. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15522_moss,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                3, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15527_toadstool. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15527_toadstool,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                20L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15537_truffle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15537_truffle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                7, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                12, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                2, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                4, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
/* Template chunk 6 complete. */
        /* Creature template: 15545_spores. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15545_spores,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                5, /* dice faces */
                8, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'm', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                25, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                2, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                20480, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15552_venus_flytrap. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15552_venus_flytrap,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                4, /* dice faces */
                1, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15566_sundew. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15566_sundew,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                5, /* dice faces */
                1, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15573_pitcher_plant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15573_pitcher_plant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                2, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15587_cactus. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15587_cactus,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                5, /* dice faces */
                2, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                2, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                3, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15594_mesquite_tree. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15594_mesquite_tree,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                3, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                3, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15608_treeant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15608_treeant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                5, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                5, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                1 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15869, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15616_triffid. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15616_triffid,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                5, /* dice faces */
                15, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                ';', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                4, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                5, /* damage bonus */
                25, /* base armour */
                200, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                20480, /* second class grant table */
                4, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15624_rat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15624_rat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_ANIMAL),
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                6, /* dice faces */
                2, /* base hit points */
                2L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'r', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                125, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14085_bat. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14085_bat,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)((unsigned char far *)&bestiary_data + FORM_TABLE_DRAG_BAT),
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                2L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'b', /* display glyph */
                10, /* armour rating */
                75, /* shield rating */
                1, /* minimum level */
                5, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                10, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14073_lizard. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14073_lizard,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                3L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                15, /* to-hit bonus */
                1, /* damage bonus */
                8, /* base armour */
                115, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15628_possum. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15628_possum,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                25L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                8, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                5, /* to-hit bonus */
                1, /* damage bonus */
                7, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15635_raccoon. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15635_raccoon,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                25L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                2, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                3, /* damage bonus */
                12, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14996_dog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14996_dog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                40L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                8, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                4, /* damage bonus */
                15, /* base armour */
                125, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15643_hyena. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15643_hyena,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                75L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                11, /* strength */
                10, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                7, /* damage bonus */
                15, /* base armour */
                140, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15649_giant_bear. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15649_giant_bear,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                5, /* minimum level */
                5, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                13, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15660_water_buffalo. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15660_water_buffalo,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                5, /* minimum level */
                5, /* movement pace */
                15, /* strength */
                6, /* intelligence */
                11, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                20, /* to-hit bonus */
                15, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15674_giant_sloth. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15674_giant_sloth,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                15, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                7, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15686_large_dog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15686_large_dog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                6, /* movement pace */
                14, /* strength */
                12, /* intelligence */
                19, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15297_wolf. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15297_wolf,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                7, /* minimum level */
                5, /* movement pace */
                18, /* strength */
                13, /* intelligence */
                20, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                9, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
/* Template chunk 7 complete. */
        /* Creature template: 15696_panther. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15696_panther,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                14, /* intelligence */
                21, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                11, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15704_jaguar. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15704_jaguar,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                14, /* intelligence */
                21, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                11, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15711_leopard. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15711_leopard,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                14, /* intelligence */
                21, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                13, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15719_lion. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15719_lion,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                14, /* intelligence */
                21, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15724_sabertooth_tiger. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15724_sabertooth_tiger,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                18, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                12, /* minimum level */
                4, /* movement pace */
                22, /* strength */
                14, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15741_war_dog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15741_war_dog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                13, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                12, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                50, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15749_centaur. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15749_centaur,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                9, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                8000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                60, /* armour rating */
                180, /* shield rating */
                15, /* minimum level */
                4, /* movement pace */
                19, /* strength */
                12, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15757_pegasus. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15757_pegasus,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'a', /* display glyph */
                75, /* armour rating */
                200, /* shield rating */
                19, /* minimum level */
                3, /* movement pace */
                19, /* strength */
                15, /* intelligence */
                22, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                -24576, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15765_frog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15765_frog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                2L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                10, /* armour rating */
                20, /* shield rating */
                1, /* minimum level */
                8, /* movement pace */
                15, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                1, /* damage bonus */
                5, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15770_salamander. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15770_salamander,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                2L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                10, /* armour rating */
                75, /* shield rating */
                1, /* minimum level */
                8, /* movement pace */
                13, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                1, /* damage bonus */
                10, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15781_toad. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15781_toad,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                3L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                10, /* armour rating */
                20, /* shield rating */
                1, /* minimum level */
                8, /* movement pace */
                15, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                8, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15786_bullfrog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15786_bullfrog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                40L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                10, /* armour rating */
                30, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                4, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15795_giant_toad. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15795_giant_toad,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                25L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                30, /* armour rating */
                100, /* shield rating */
                3, /* minimum level */
                7, /* movement pace */
                18, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                5, /* damage bonus */
                7, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15806_killer_frog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15806_killer_frog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                25L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                30, /* armour rating */
                75, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                12, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15818_poison_toad. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15818_poison_toad,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                0, /* base hit points */
                75L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                60, /* armour rating */
                40, /* shield rating */
                7, /* minimum level */
                7, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16125, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15830_carnivorous_frog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15830_carnivorous_frog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                120, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                5, /* movement pace */
                20, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                9, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                256, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15847_red_speckled_frog. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15847_red_speckled_frog,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                60, /* armour rating */
                50, /* shield rating */
                12, /* minimum level */
                4, /* movement pace */
                20, /* strength */
                6, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                11, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15357, /* second class grant table */
                256, /* third class grant table */
                16384, /* fourth class grant table */
                32, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15865_giant_flying_vampire_fro. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15865_giant_flying_vampire_fro,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                10, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'f', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                3, /* movement pace */
                25, /* strength */
                6, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                11, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15869, /* second class grant table */
                256, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15891_giant_ant. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15891_giant_ant,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                6, /* dice faces */
                1, /* base hit points */
                20L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                1, /* minimum level */
                6, /* movement pace */
                12, /* strength */
                6, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                2, /* damage bonus */
                1, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15870, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15901_housefly. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15901_housefly,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                3, /* dice faces */
                1, /* base hit points */
                20L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                1, /* minimum level */
                5, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                1, /* damage bonus */
                1, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16316, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
/* Template chunk 8 complete. */
        /* Creature template: 15910_giant_scorpian. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15910_giant_scorpian,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                8, /* dice faces */
                1, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                3, /* damage bonus */
                5, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15868, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15925_giant_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15925_giant_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                1, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                30L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                2, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15868, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15938_giant_centipede. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15938_giant_centipede,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                6, /* dice faces */
                2, /* base hit points */
                20L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                6, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                3, /* damage bonus */
                20, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15865, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15954_giant_spider. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15954_giant_spider,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                20L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                5, /* movement pace */
                13, /* strength */
                6, /* intelligence */
                14, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                7, /* damage bonus */
                15, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15865, /* second class grant table */
                2304, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15967_behemoth_earwig. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15967_behemoth_earwig,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                7, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                3, /* damage bonus */
                10, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15983_giant_wasp. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15983_giant_wasp,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                2, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                6, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                5, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                -24576, /* fourth class grant table */
                16, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 15994_dinosaur_tick. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_15994_dinosaur_tick,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                10, /* damage bonus */
                10, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16008_silkworm. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16008_silkworm,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                15, /* damage bonus */
                10, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                2048, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16017_blue_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16017_blue_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                12, /* damage bonus */
                35, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16029_ice_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16029_ice_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                16, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                8, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16040_boring_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16040_boring_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                10, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16054_stag_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16054_stag_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                5, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                18, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                55, /* to-hit bonus */
                12, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16066_iridescent_beetle. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16066_iridescent_beetle,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                4, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                8, /* minimum level */
                8, /* movement pace */
                19, /* strength */
                6, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                65, /* base armour */
                120, /* base stealth */
                4 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                0, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16084_mantis. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16084_mantis,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                12, /* minimum level */
                5, /* movement pace */
                22, /* strength */
                18, /* intelligence */
                24, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                75, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                256, /* third class grant table */
                8192, /* fourth class grant table */
                2, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16091_shelob. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16091_shelob,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                12, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                4, /* movement pace */
                25, /* strength */
                18, /* intelligence */
                30, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                2312, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            28672 /* flags */
        },
        /* Creature template: 16098_mothra. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16098_mothra,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                18, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'i', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                3, /* movement pace */
                25, /* strength */
                18, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15858, /* second class grant table */
                2316, /* third class grant table */
                -24576, /* fourth class grant table */
                18, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: template 196. */
        {
            /* Name fragment used in descriptions. */
            (char far *)related_fallback_text,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                1, /* base hit points */
                1L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                10, /* movement pace */
                10, /* strength */
                10, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                10, /* to-hit bonus */
                1, /* damage bonus */
                10, /* base armour */
                110, /* base stealth */
                5 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 14016_fighter. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14016_fighter,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                9, /* damage bonus */
                25, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 14642_mage. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14642_mage,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'I', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                5, /* damage bonus */
                15, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                2, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 16117_ranger. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16117_ranger,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                7, /* damage bonus */
                25, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            4096 /* flags */
        },
/* Template chunk 9 complete. */
        /* Creature template: 16124_knight. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16124_knight,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                8, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                9, /* damage bonus */
                35, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            4096 /* flags */
        },
        /* Creature template: 16131_assassin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16131_assassin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                70, /* to-hit bonus */
                9, /* damage bonus */
                35, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            28672 /* flags */
        },
        /* Creature template: 16140_monk. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16140_monk,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                8, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                55, /* to-hit bonus */
                9, /* damage bonus */
                30, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            4100 /* flags */
        },
        /* Creature template: 16145_illusionist. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16145_illusionist,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                5, /* damage bonus */
                35, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                12418, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 16157_necromancer. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16157_necromancer,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'I', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                5, /* damage bonus */
                25, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15840, /* second class grant table */
                2, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            -32768 /* flags */
        },
        /* Creature template: 16169_alchemist. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16169_alchemist,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'I', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                5, /* damage bonus */
                25, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15856, /* second class grant table */
                2, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                2 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16179_rogue. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16179_rogue,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                9, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                8, /* damage bonus */
                45, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16185_thief. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16185_thief,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                8, /* movement pace */
                14, /* strength */
                18, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                5, /* damage bonus */
                40, /* base armour */
                175, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                672, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            28672 /* flags */
        },
        /* Creature template: 14802_priest. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_14802_priest,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                60, /* to-hit bonus */
                6, /* damage bonus */
                35, /* base armour */
                110, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            -24572 /* flags */
        },
        /* Creature template: 16191_ninja. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16191_ninja,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                19, /* intelligence */
                13, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                7, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                928, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1024 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16197_druid. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16197_druid,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                10, /* movement pace */
                12, /* strength */
                15, /* intelligence */
                15, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                60, /* to-hit bonus */
                6, /* damage bonus */
                45, /* base armour */
                115, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -7680, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                4, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            4100 /* flags */
        },
        /* Creature template: 16203_paladin. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16203_paladin,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                9, /* movement pace */
                17, /* strength */
                15, /* intelligence */
                15, /* agility */
                13, /* wisdom */
                14, /* constitution */
                15, /* charisma */
                70, /* to-hit bonus */
                7, /* damage bonus */
                55, /* base armour */
                115, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            4 /* flags */
        },
        /* Creature template: 16211_city_guard. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16211_city_guard,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                15, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                86, /* to-hit bonus */
                9, /* damage bonus */
                55, /* base armour */
                110, /* base stealth */
                7 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16222_shopkeeper. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16222_shopkeeper,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                12, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                95, /* to-hit bonus */
                9, /* damage bonus */
                55, /* base armour */
                100, /* base stealth */
                7 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                2048, /* first class grant table */
                -15872, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16233_master_fighter. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16233_master_fighter,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                7, /* movement pace */
                22, /* strength */
                12, /* intelligence */
                20, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                85, /* to-hit bonus */
                9, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 16248_master_thief. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16248_master_thief,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                5, /* movement pace */
                18, /* strength */
                12, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                75, /* to-hit bonus */
                6, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                640, /* third class grant table */
                8192, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            5, /* traits */
            28672 /* flags */
        },
        /* Creature template: 16261_bishop. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16261_bishop,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                18, /* strength */
                15, /* intelligence */
                25, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                60, /* to-hit bonus */
                7, /* damage bonus */
                55, /* base armour */
                125, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            29, /* traits */
            -24572 /* flags */
        },
        /* Creature template: 16268_samurai. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16268_samurai,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                9, /* movement pace */
                22, /* strength */
                15, /* intelligence */
                30, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                8, /* damage bonus */
                65, /* base armour */
                130, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1026 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            21, /* traits */
            4096 /* flags */
        },
        /* Creature template: 16276_priestess. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16276_priestess,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                5, /* movement pace */
                14, /* strength */
                15, /* intelligence */
                25, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                95, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -7680, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            -24572 /* flags */
        },
        /* Creature template: 16286_cardinal. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16286_cardinal,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'H', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                10, /* minimum level */
                8, /* movement pace */
                17, /* strength */
                15, /* intelligence */
                25, /* agility */
                13, /* wisdom */
                14, /* constitution */
                15, /* charisma */
                99, /* to-hit bonus */
                16, /* damage bonus */
                60, /* base armour */
                150, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                32, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            13, /* traits */
            -24572 /* flags */
        },
/* Template chunk 10 complete. */
        /* Creature template: 16295_old_crone. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16295_old_crone,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                700L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                15, /* minimum level */
                7, /* movement pace */
                19, /* strength */
                15, /* intelligence */
                25, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                80, /* to-hit bonus */
                15, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                331, /* first class grant table */
                -15872, /* second class grant table */
                10, /* third class grant table */
                8192, /* fourth class grant table */
                2336, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            28673 /* flags */
        },
        /* Creature template: 16305_witch. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16305_witch,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                1200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                20, /* minimum level */
                4, /* movement pace */
                20, /* strength */
                16, /* intelligence */
                35, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                80, /* to-hit bonus */
                17, /* damage bonus */
                55, /* base armour */
                140, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                17740, /* first class grant table */
                -15871, /* second class grant table */
                30, /* third class grant table */
                -24576, /* fourth class grant table */
                2866, /* fifth class grant table */
                1042 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            1, /* traits */
            28672 /* flags */
        },
        /* Creature template: 16311_jelly. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16311_jelly,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                1, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                1, /* minimum level */
                15, /* movement pace */
                10, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                3, /* damage bonus */
                5, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16376, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                2048, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16317_ooze_cube. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16317_ooze_cube,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                2, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                5L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                5, /* minimum level */
                15, /* movement pace */
                12, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                3, /* damage bonus */
                15, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16376, /* second class grant table */
                16384, /* third class grant table */
                0, /* fourth class grant table */
                2048, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16327_red_jelly. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16327_red_jelly,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                3, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                9, /* minimum level */
                15, /* movement pace */
                12, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                20, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16376, /* second class grant table */
                0, /* third class grant table */
                16384, /* fourth class grant table */
                2048, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16337_black_ooze. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16337_black_ooze,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                15, /* base hit points */
                10L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                10, /* armour rating */
                10, /* shield rating */
                12, /* minimum level */
                7, /* movement pace */
                17, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                25, /* to-hit bonus */
                5, /* damage bonus */
                25, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16376, /* second class grant table */
                16385, /* third class grant table */
                4, /* fourth class grant table */
                2304, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16348_blob. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16348_blob,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                70, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                4, /* movement pace */
                25, /* strength */
                14, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                35, /* to-hit bonus */
                5, /* damage bonus */
                50, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                256, /* first class grant table */
                -15360, /* second class grant table */
                264, /* third class grant table */
                0, /* fourth class grant table */
                2304, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16353_giant_amoeba. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16353_giant_amoeba,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                8, /* dice count */
                8, /* dice faces */
                45, /* base hit points */
                3000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                50, /* armour rating */
                175, /* shield rating */
                15, /* minimum level */
                4, /* movement pace */
                22, /* strength */
                14, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                40, /* to-hit bonus */
                5, /* damage bonus */
                50, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15348, /* second class grant table */
                8, /* third class grant table */
                0, /* fourth class grant table */
                2304, /* fifth class grant table */
                0 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16366_orange_slime. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16366_orange_slime,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                5000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                30, /* armour rating */
                10, /* shield rating */
                15, /* minimum level */
                2, /* movement pace */
                22, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                40, /* to-hit bonus */
                7, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                -32512, /* first class grant table */
                -16376, /* second class grant table */
                24604, /* third class grant table */
                0, /* fourth class grant table */
                2512, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16379_ochre_jelly. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16379_ochre_jelly,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                35, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'j', /* display glyph */
                60, /* armour rating */
                10, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                25, /* strength */
                6, /* intelligence */
                10, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                45, /* to-hit bonus */
                9, /* damage bonus */
                75, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -11256, /* second class grant table */
                16392, /* third class grant table */
                0, /* fourth class grant table */
                2512, /* fifth class grant table */
                16 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16391_air_elemental. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16391_air_elemental,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                14, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '#', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                18, /* strength */
                18, /* intelligence */
                25, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                192, /* first class grant table */
                -16384, /* second class grant table */
                1080, /* third class grant table */
                -28352, /* fourth class grant table */
                3024, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16405_water_elemental. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16405_water_elemental,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                14, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_WATER, /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                19, /* strength */
                18, /* intelligence */
                25, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                -32768, /* first class grant table */
                -16376, /* second class grant table */
                4136, /* third class grant table */
                4097, /* fourth class grant table */
                3008, /* fifth class grant table */
                1041 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16421_earth_elemental. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16421_earth_elemental,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                14, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                TPLG_EARTH, /* display glyph */
                60, /* armour rating */
                200, /* shield rating */
                20, /* minimum level */
                2, /* movement pace */
                25, /* strength */
                18, /* intelligence */
                25, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -13312, /* second class grant table */
                44, /* third class grant table */
                4224, /* fourth class grant table */
                2528, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16437_fire_elemental. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16437_fire_elemental,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                14, /* dice count */
                8, /* dice faces */
                40, /* base hit points */
                17000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '~', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                1, /* movement pace */
                19, /* strength */
                18, /* intelligence */
                25, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                45, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                16400, /* first class grant table */
                -16384, /* second class grant table */
                40, /* third class grant table */
                20480, /* fourth class grant table */
                2528, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16452_cherub. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16452_cherub,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                10000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'Z', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                20, /* minimum level */
                3, /* movement pace */
                18, /* strength */
                18, /* intelligence */
                20, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                50, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                92, /* first class grant table */
                -15872, /* second class grant table */
                1147, /* third class grant table */
                -27840, /* fourth class grant table */
                -29711, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            4 /* flags */
        },
        /* Creature template: 16459_angel. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16459_angel,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                15000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'Z', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                22, /* minimum level */
                2, /* movement pace */
                25, /* strength */
                24, /* intelligence */
                25, /* agility */
                20, /* wisdom */
                20, /* constitution */
                20, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                92, /* first class grant table */
                -15872, /* second class grant table */
                1147, /* third class grant table */
                -27840, /* fourth class grant table */
                -29711, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            4 /* flags */
        },
        /* Creature template: 16465_seraphim. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16465_seraphim,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                16000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'Z', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                24, /* minimum level */
                2, /* movement pace */
                27, /* strength */
                25, /* intelligence */
                30, /* agility */
                22, /* wisdom */
                22, /* constitution */
                22, /* charisma */
                85, /* to-hit bonus */
                35, /* damage bonus */
                65, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                92, /* first class grant table */
                -15872, /* second class grant table */
                1147, /* third class grant table */
                -27840, /* fourth class grant table */
                -29711, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            4 /* flags */
        },
        /* Creature template: 16474_holy_avenger. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16474_holy_avenger,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                20000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'Z', /* display glyph */
                60, /* armour rating */
                100, /* shield rating */
                28, /* minimum level */
                1, /* movement pace */
                30, /* strength */
                28, /* intelligence */
                35, /* agility */
                24, /* wisdom */
                24, /* constitution */
                24, /* charisma */
                95, /* to-hit bonus */
                45, /* damage bonus */
                80, /* base armour */
                200, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                92, /* first class grant table */
                -15872, /* second class grant table */
                1147, /* third class grant table */
                -27840, /* fourth class grant table */
                -29711, /* fifth class grant table */
                1040 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            -32768, /* traits */
            4 /* flags */
        },
        /* Creature template: 16487_alligator_snapper. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16487_alligator_snapper,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                200L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                12, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                65, /* to-hit bonus */
                13, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16505_alligator. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16505_alligator,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                14, /* strength */
                10, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                13, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
/* Template chunk 11 complete. */
        /* Creature template: 16515_crocodile. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16515_crocodile,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                8, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                8, /* minimum level */
                4, /* movement pace */
                14, /* strength */
                10, /* intelligence */
                12, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                65, /* to-hit bonus */
                15, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -16381, /* second class grant table */
                0, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16525_giant_pirhana. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16525_giant_pirhana,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                5, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                4, /* movement pace */
                12, /* strength */
                10, /* intelligence */
                15, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                2, /* second class grant table */
                64, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16539_giant_octopus. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16539_giant_octopus,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                7, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                4, /* movement pace */
                20, /* strength */
                10, /* intelligence */
                16, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                20, /* damage bonus */
                25, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                0, /* second class grant table */
                0, /* third class grant table */
                2048, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16553_merman. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16553_merman,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                4, /* dice count */
                8, /* dice faces */
                12, /* base hit points */
                100L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'F', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                10, /* minimum level */
                6, /* movement pace */
                19, /* strength */
                12, /* intelligence */
                18, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                7, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 16560_creature. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16560_creature,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                6, /* dice count */
                8, /* dice faces */
                20, /* base hit points */
                1000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                '@', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                15, /* minimum level */
                6, /* movement pace */
                22, /* strength */
                12, /* intelligence */
                18, /* agility */
                12, /* wisdom */
                12, /* constitution */
                12, /* charisma */
                50, /* to-hit bonus */
                7, /* damage bonus */
                45, /* base armour */
                120, /* base stealth */
                0 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                288, /* third class grant table */
                0, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            4, /* traits */
            -28672 /* flags */
        },
        /* Creature template: 16569_nellie. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16569_nellie,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                10, /* dice count */
                8, /* dice faces */
                25, /* base hit points */
                15000L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                60, /* armour rating */
                120, /* shield rating */
                20, /* minimum level */
                3, /* movement pace */
                25, /* strength */
                12, /* intelligence */
                18, /* agility */
                10, /* wisdom */
                10, /* constitution */
                10, /* charisma */
                75, /* to-hit bonus */
                25, /* damage bonus */
                55, /* base armour */
                120, /* base stealth */
                6 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                -32768, /* first class grant table */
                1032, /* second class grant table */
                4096, /* third class grant table */
                1, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
        /* Creature template: 16576_kraken. */
        {
            /* Name fragment used in descriptions. */
            (char far *)bestiary_text_16576_kraken,
            /* Optional table of adjective/age form-name indices. */
            (qmajik_bestiary_name_index far *)0,
            /* Hit-point roll and experience reward. */
            {
                15, /* dice count */
                8, /* dice faces */
                30, /* base hit points */
                22500L /* experience */
            },
            /* Values copied into the creature record. */
            {
                'v', /* display glyph */
                90, /* armour rating */
                44, /* shield rating */
                25, /* minimum level */
                2, /* movement pace */
                30, /* strength */
                22, /* intelligence */
                23, /* agility */
                15, /* wisdom */
                15, /* constitution */
                15, /* charisma */
                95, /* to-hit bonus */
                45, /* damage bonus */
                55, /* base armour */
                150, /* base stealth */
                2 /* initial modes */
            },
            /* Bitsets selecting entries in the class grant tables. */
            {
                0, /* first class grant table */
                -15872, /* second class grant table */
                0, /* third class grant table */
                2048, /* fourth class grant table */
                0, /* fifth class grant table */
                1 /* sixth class grant table */
            },
            /* Cross-table traits and extra-copy/temperament flags. */
            0, /* traits */
            16384 /* flags */
        },
/* Template chunk 12 complete. */
#endif
