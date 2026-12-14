#ifndef ATLAS_H
#define ATLAS_H
#define ATLAS_W 4096
#define ATLAS_H_PX 2048
#define TERR_COLS 8
#define TERR_ROWS 3
#define TERR_CELL 288
#define TERR_PAD 16
#define TT_SOIL 0
#define TT_RICHSOIL 1
#define TT_GRAVEL 2
#define TT_SAND 3
#define TT_MARSH 4
#define TT_MUD 5
#define TT_SHALLOW 6
#define TT_DEEP 7
#define TT_ICE 8
#define TT_STONY 9
#define TT_ROUGHSTONE 10
#define TT_SMOOTHSTONE 11
#define TT_ROCKWALL 12
#define TT_SNOW 13
#define TT_WOODFLOOR 14
#define TT_STRAW 15
#define TT_CONCRETE 16
#define TT_STEEL 17
#define TT_CARPET 18
#define TT_STONETILE 19
#define TT_FLAGSTONE 20
#define TT_STERILE 21
#define TT_BRIDGE 22
#define TT_HARDPAN 23
#define TT_COUNT 24
#define SPG_ICON 0
#define SPN_ICON 61
#define SPG_FX 61
#define SPN_FX 24
#define SPG_BODY 85
#define SPN_BODY 15
#define SPG_HEAD 100
#define SPN_HEAD 18
#define SPG_HAIR 118
#define SPN_HAIR 42
#define SPG_APPAREL 160
#define SPN_APPAREL 105
#define SPG_HAT 265
#define SPN_HAT 15
#define SPG_WEAPON 280
#define SPN_WEAPON 16
#define SPG_MECH 296
#define SPN_MECH 9
#define SPG_ANIMAL 305
#define SPN_ANIMAL 75
#define SPG_PLANT_SMALL 380
#define SPN_PLANT_SMALL 15
#define SPG_CROP 395
#define SPN_CROP 9
#define SPG_TREE 404
#define SPN_TREE 13
#define SPG_TREE_BARE 417
#define SPN_TREE_BARE 6
#define SPG_ITEM 423
#define SPN_ITEM 36
#define SPG_WALL 459
#define SPN_WALL 16
#define SPG_SANDBAG 475
#define SPN_SANDBAG 16
#define SPG_BLD 491
#define SPN_BLD 59
#define SP_ic_mine 0
#define SP_ic_chop 1
#define SP_ic_harvest 2
#define SP_ic_cut 3
#define SP_ic_haul 4
#define SP_ic_hunt 5
#define SP_ic_tame 6
#define SP_ic_slaughter 7
#define SP_ic_deconstruct 8
#define SP_ic_cancel 9
#define SP_ic_forbid 10
#define SP_ic_allow 11
#define SP_ic_draft 12
#define SP_ic_rotate 13
#define SP_ic_stockpile 14
#define SP_ic_grow 15
#define SP_ic_dump 16
#define SP_ic_home 17
#define SP_ic_erase 18
#define SP_ic_area 19
#define SP_ic_power 20
#define SP_ic_nopower 21
#define SP_ic_fuel 22
#define SP_ic_bills 23
#define SP_ic_research 24
#define SP_ic_letter 25
#define SP_ic_alert 26
#define SP_ic_passion1 27
#define SP_ic_passion2 28
#define SP_ic_sleep 29
#define SP_ic_food 30
#define SP_ic_heart 31
#define SP_ic_medical 32
#define SP_ic_prisoner 33
#define SP_ic_attack 34
#define SP_ic_star 35
#define SP_ic_skull 36
#define SP_ic_gear 37
#define SP_ic_temp 38
#define SP_ic_floor 39
#define SP_ic_wall 40
#define SP_ic_door 41
#define SP_ic_furniture 42
#define SP_ic_production 43
#define SP_ic_security 44
#define SP_ic_misc 45
#define SP_ic_joy 46
#define SP_ic_trade 47
#define SP_ic_claim 48
#define SP_ic_plus 49
#define SP_ic_minus 50
#define SP_ic_up 51
#define SP_ic_down 52
#define SP_ic_copy 53
#define SP_ic_paint 54
#define SP_ic_eye 55
#define SP_ic_flee 56
#define SP_ic_hold 57
#define SP_ic_roof 58
#define SP_ic_noroof 59
#define SP_ic_priority 60
#define SP_fx_fire_0 61
#define SP_fx_fire_1 62
#define SP_fx_fire_2 63
#define SP_fx_fire_3 64
#define SP_fx_smoke 65
#define SP_fx_glow 66
#define SP_fx_shadow 67
#define SP_fx_circle 68
#define SP_fx_white 69
#define SP_fx_blood_0 70
#define SP_fx_blood_1 71
#define SP_fx_dirt_0 72
#define SP_fx_dirt_1 73
#define SP_fx_vomit_0 74
#define SP_fx_vomit_1 75
#define SP_fx_ash_0 76
#define SP_fx_ash_1 77
#define SP_fx_rubble_0 78
#define SP_fx_rubble_1 79
#define SP_fx_bullet 80
#define SP_fx_arrow 81
#define SP_fx_burst 82
#define SP_fx_bubble 83
#define SP_fx_lightning 84
#define SP_body_0_0 85
#define SP_body_0_1 86
#define SP_body_0_2 87
#define SP_body_1_0 88
#define SP_body_1_1 89
#define SP_body_1_2 90
#define SP_body_2_0 91
#define SP_body_2_1 92
#define SP_body_2_2 93
#define SP_body_3_0 94
#define SP_body_3_1 95
#define SP_body_3_2 96
#define SP_body_4_0 97
#define SP_body_4_1 98
#define SP_body_4_2 99
#define SP_head_0_0 100
#define SP_head_0_1 101
#define SP_head_0_2 102
#define SP_head_1_0 103
#define SP_head_1_1 104
#define SP_head_1_2 105
#define SP_head_2_0 106
#define SP_head_2_1 107
#define SP_head_2_2 108
#define SP_head_3_0 109
#define SP_head_3_1 110
#define SP_head_3_2 111
#define SP_head_4_0 112
#define SP_head_4_1 113
#define SP_head_4_2 114
#define SP_head_5_0 115
#define SP_head_5_1 116
#define SP_head_5_2 117
#define SP_hair_buzz_0 118
#define SP_hair_buzz_1 119
#define SP_hair_buzz_2 120
#define SP_hair_short_0 121
#define SP_hair_short_1 122
#define SP_hair_short_2 123
#define SP_hair_crop_0 124
#define SP_hair_crop_1 125
#define SP_hair_crop_2 126
#define SP_hair_mop_0 127
#define SP_hair_mop_1 128
#define SP_hair_mop_2 129
#define SP_hair_bob_0 130
#define SP_hair_bob_1 131
#define SP_hair_bob_2 132
#define SP_hair_long_0 133
#define SP_hair_long_1 134
#define SP_hair_long_2 135
#define SP_hair_ponytail_0 136
#define SP_hair_ponytail_1 137
#define SP_hair_ponytail_2 138
#define SP_hair_bun_0 139
#define SP_hair_bun_1 140
#define SP_hair_bun_2 141
#define SP_hair_afro_0 142
#define SP_hair_afro_1 143
#define SP_hair_afro_2 144
#define SP_hair_mohawk_0 145
#define SP_hair_mohawk_1 146
#define SP_hair_mohawk_2 147
#define SP_hair_spiky_0 148
#define SP_hair_spiky_1 149
#define SP_hair_spiky_2 150
#define SP_hair_braids_0 151
#define SP_hair_braids_1 152
#define SP_hair_braids_2 153
#define SP_hair_curly_0 154
#define SP_hair_curly_1 155
#define SP_hair_curly_2 156
#define SP_hair_slick_0 157
#define SP_hair_slick_1 158
#define SP_hair_slick_2 159
#define SP_app_tshirt_0_0 160
#define SP_app_tshirt_0_1 161
#define SP_app_tshirt_0_2 162
#define SP_app_tshirt_1_0 163
#define SP_app_tshirt_1_1 164
#define SP_app_tshirt_1_2 165
#define SP_app_tshirt_2_0 166
#define SP_app_tshirt_2_1 167
#define SP_app_tshirt_2_2 168
#define SP_app_tshirt_3_0 169
#define SP_app_tshirt_3_1 170
#define SP_app_tshirt_3_2 171
#define SP_app_tshirt_4_0 172
#define SP_app_tshirt_4_1 173
#define SP_app_tshirt_4_2 174
#define SP_app_shirt_0_0 175
#define SP_app_shirt_0_1 176
#define SP_app_shirt_0_2 177
#define SP_app_shirt_1_0 178
#define SP_app_shirt_1_1 179
#define SP_app_shirt_1_2 180
#define SP_app_shirt_2_0 181
#define SP_app_shirt_2_1 182
#define SP_app_shirt_2_2 183
#define SP_app_shirt_3_0 184
#define SP_app_shirt_3_1 185
#define SP_app_shirt_3_2 186
#define SP_app_shirt_4_0 187
#define SP_app_shirt_4_1 188
#define SP_app_shirt_4_2 189
#define SP_app_jacket_0_0 190
#define SP_app_jacket_0_1 191
#define SP_app_jacket_0_2 192
#define SP_app_jacket_1_0 193
#define SP_app_jacket_1_1 194
#define SP_app_jacket_1_2 195
#define SP_app_jacket_2_0 196
#define SP_app_jacket_2_1 197
#define SP_app_jacket_2_2 198
#define SP_app_jacket_3_0 199
#define SP_app_jacket_3_1 200
#define SP_app_jacket_3_2 201
#define SP_app_jacket_4_0 202
#define SP_app_jacket_4_1 203
#define SP_app_jacket_4_2 204
#define SP_app_duster_0_0 205
#define SP_app_duster_0_1 206
#define SP_app_duster_0_2 207
#define SP_app_duster_1_0 208
#define SP_app_duster_1_1 209
#define SP_app_duster_1_2 210
#define SP_app_duster_2_0 211
#define SP_app_duster_2_1 212
#define SP_app_duster_2_2 213
#define SP_app_duster_3_0 214
#define SP_app_duster_3_1 215
#define SP_app_duster_3_2 216
#define SP_app_duster_4_0 217
#define SP_app_duster_4_1 218
#define SP_app_duster_4_2 219
#define SP_app_parka_0_0 220
#define SP_app_parka_0_1 221
#define SP_app_parka_0_2 222
#define SP_app_parka_1_0 223
#define SP_app_parka_1_1 224
#define SP_app_parka_1_2 225
#define SP_app_parka_2_0 226
#define SP_app_parka_2_1 227
#define SP_app_parka_2_2 228
#define SP_app_parka_3_0 229
#define SP_app_parka_3_1 230
#define SP_app_parka_3_2 231
#define SP_app_parka_4_0 232
#define SP_app_parka_4_1 233
#define SP_app_parka_4_2 234
#define SP_app_vest_0_0 235
#define SP_app_vest_0_1 236
#define SP_app_vest_0_2 237
#define SP_app_vest_1_0 238
#define SP_app_vest_1_1 239
#define SP_app_vest_1_2 240
#define SP_app_vest_2_0 241
#define SP_app_vest_2_1 242
#define SP_app_vest_2_2 243
#define SP_app_vest_3_0 244
#define SP_app_vest_3_1 245
#define SP_app_vest_3_2 246
#define SP_app_vest_4_0 247
#define SP_app_vest_4_1 248
#define SP_app_vest_4_2 249
#define SP_app_tribal_0_0 250
#define SP_app_tribal_0_1 251
#define SP_app_tribal_0_2 252
#define SP_app_tribal_1_0 253
#define SP_app_tribal_1_1 254
#define SP_app_tribal_1_2 255
#define SP_app_tribal_2_0 256
#define SP_app_tribal_2_1 257
#define SP_app_tribal_2_2 258
#define SP_app_tribal_3_0 259
#define SP_app_tribal_3_1 260
#define SP_app_tribal_3_2 261
#define SP_app_tribal_4_0 262
#define SP_app_tribal_4_1 263
#define SP_app_tribal_4_2 264
#define SP_hat_tuque_0 265
#define SP_hat_tuque_1 266
#define SP_hat_tuque_2 267
#define SP_hat_widehat_0 268
#define SP_hat_widehat_1 269
#define SP_hat_widehat_2 270
#define SP_hat_helmet_0 271
#define SP_hat_helmet_1 272
#define SP_hat_helmet_2 273
#define SP_hat_flakhelm_0 274
#define SP_hat_flakhelm_1 275
#define SP_hat_flakhelm_2 276
#define SP_hat_hood_0 277
#define SP_hat_hood_1 278
#define SP_hat_hood_2 279
#define SP_wpn_revolver 280
#define SP_wpn_autopistol 281
#define SP_wpn_boltrifle 282
#define SP_wpn_shotgun 283
#define SP_wpn_assault 284
#define SP_wpn_lmg 285
#define SP_wpn_sniper 286
#define SP_wpn_shortbow 287
#define SP_wpn_recurve 288
#define SP_wpn_pulse 289
#define SP_wpn_knife 290
#define SP_wpn_club 291
#define SP_wpn_spear 292
#define SP_wpn_mace 293
#define SP_wpn_longsword 294
#define SP_wpn_axe 295
#define SP_mech_reaper_0 296
#define SP_mech_reaper_1 297
#define SP_mech_reaper_2 298
#define SP_mech_pikeman_0 299
#define SP_mech_pikeman_1 300
#define SP_mech_pikeman_2 301
#define SP_mech_crawler_0 302
#define SP_mech_crawler_1 303
#define SP_mech_crawler_2 304
#define SP_ani_deer_0 305
#define SP_ani_deer_1 306
#define SP_ani_deer_2 307
#define SP_ani_woolox_0 308
#define SP_ani_woolox_1 309
#define SP_ani_woolox_2 310
#define SP_ani_boar_0 311
#define SP_ani_boar_1 312
#define SP_ani_boar_2 313
#define SP_ani_hare_0 314
#define SP_ani_hare_1 315
#define SP_ani_hare_2 316
#define SP_ani_squirrel_0 317
#define SP_ani_squirrel_1 318
#define SP_ani_squirrel_2 319
#define SP_ani_ibex_0 320
#define SP_ani_ibex_1 321
#define SP_ani_ibex_2 322
#define SP_ani_alpaca_0 323
#define SP_ani_alpaca_1 324
#define SP_ani_alpaca_2 325
#define SP_ani_camel_0 326
#define SP_ani_camel_1 327
#define SP_ani_camel_2 328
#define SP_ani_caribou_0 329
#define SP_ani_caribou_1 330
#define SP_ani_caribou_2 331
#define SP_ani_wolf_0 332
#define SP_ani_wolf_1 333
#define SP_ani_wolf_2 334
#define SP_ani_bear_0 335
#define SP_ani_bear_1 336
#define SP_ani_bear_2 337
#define SP_ani_polarbear_0 338
#define SP_ani_polarbear_1 339
#define SP_ani_polarbear_2 340
#define SP_ani_cougar_0 341
#define SP_ani_cougar_1 342
#define SP_ani_cougar_2 343
#define SP_ani_fox_0 344
#define SP_ani_fox_1 345
#define SP_ani_fox_2 346
#define SP_ani_arcticfox_0 347
#define SP_ani_arcticfox_1 348
#define SP_ani_arcticfox_2 349
#define SP_ani_cow_0 350
#define SP_ani_cow_1 351
#define SP_ani_cow_2 352
#define SP_ani_pig_0 353
#define SP_ani_pig_1 354
#define SP_ani_pig_2 355
#define SP_ani_dog_0 356
#define SP_ani_dog_1 357
#define SP_ani_dog_2 358
#define SP_ani_cat_0 359
#define SP_ani_cat_1 360
#define SP_ani_cat_2 361
#define SP_ani_glimmerhorn_0 362
#define SP_ani_glimmerhorn_1 363
#define SP_ani_glimmerhorn_2 364
#define SP_ani_blastback_0 365
#define SP_ani_blastback_1 366
#define SP_ani_blastback_2 367
#define SP_ani_rat_0 368
#define SP_ani_rat_1 369
#define SP_ani_rat_2 370
#define SP_ani_horse_0 371
#define SP_ani_horse_1 372
#define SP_ani_horse_2 373
#define SP_ani_chicken_0 374
#define SP_ani_chicken_1 375
#define SP_ani_chicken_2 376
#define SP_ani_tortoise_0 377
#define SP_ani_tortoise_1 378
#define SP_ani_tortoise_2 379
#define SP_grass_0 380
#define SP_grass_1 381
#define SP_grass_2 382
#define SP_tallgrass_0 383
#define SP_tallgrass_1 384
#define SP_shrub_bush 385
#define SP_shrub_berry 386
#define SP_shrub_berry_empty 387
#define SP_shrub_bramble 388
#define SP_shrub_desertshrub 389
#define SP_shrub_moss 390
#define SP_shrub_sunfruit 391
#define SP_shrub_mendroot 392
#define SP_plant_pincushion 393
#define SP_plant_agave 394
#define SP_crop_rice 395
#define SP_crop_potato 396
#define SP_crop_corn 397
#define SP_crop_strawberry 398
#define SP_crop_cotton 399
#define SP_crop_haygrass 400
#define SP_crop_ironsilk 401
#define SP_crop_sprout0 402
#define SP_crop_sprout1 403
#define SP_tree_oak 404
#define SP_tree_poplar 405
#define SP_tree_pine 406
#define SP_tree_birch 407
#define SP_tree_maple 408
#define SP_tree_willow 409
#define SP_tree_palm 410
#define SP_tree_cecropia 411
#define SP_tree_bamboo 412
#define SP_tree_saguaro 413
#define SP_tree_drago 414
#define SP_tree_teak 415
#define SP_tree_spruce 416
#define SP_treebare_oak 417
#define SP_treebare_poplar 418
#define SP_treebare_birch 419
#define SP_treebare_maple 420
#define SP_treebare_willow 421
#define SP_treebare_teak 422
#define SP_item_wood 423
#define SP_item_steel 424
#define SP_item_components 425
#define SP_item_silver 426
#define SP_item_gold 427
#define SP_item_duraplate 428
#define SP_item_uranium 429
#define SP_item_jade 430
#define SP_item_chunk 431
#define SP_item_blocks 432
#define SP_item_cloth 433
#define SP_item_leather 434
#define SP_item_wool 435
#define SP_item_ironsilk 436
#define SP_item_meat 437
#define SP_item_rice 438
#define SP_item_corn 439
#define SP_item_potato 440
#define SP_item_berries 441
#define SP_item_strawberry 442
#define SP_item_milk 443
#define SP_item_eggs 444
#define SP_item_hay 445
#define SP_item_meal_simple 446
#define SP_item_meal_fine 447
#define SP_item_meal_lavish 448
#define SP_item_ration 449
#define SP_item_trailmix 450
#define SP_item_kibble 451
#define SP_item_herbalmed 452
#define SP_item_medicine 453
#define SP_item_nanomed 454
#define SP_item_sunfruit 455
#define SP_item_pants 456
#define SP_item_sculpture_s 457
#define SP_item_sculpture_l 458
#define SP_wall_0 459
#define SP_wall_1 460
#define SP_wall_2 461
#define SP_wall_3 462
#define SP_wall_4 463
#define SP_wall_5 464
#define SP_wall_6 465
#define SP_wall_7 466
#define SP_wall_8 467
#define SP_wall_9 468
#define SP_wall_10 469
#define SP_wall_11 470
#define SP_wall_12 471
#define SP_wall_13 472
#define SP_wall_14 473
#define SP_wall_15 474
#define SP_sandbag_0 475
#define SP_sandbag_1 476
#define SP_sandbag_2 477
#define SP_sandbag_3 478
#define SP_sandbag_4 479
#define SP_sandbag_5 480
#define SP_sandbag_6 481
#define SP_sandbag_7 482
#define SP_sandbag_8 483
#define SP_sandbag_9 484
#define SP_sandbag_10 485
#define SP_sandbag_11 486
#define SP_sandbag_12 487
#define SP_sandbag_13 488
#define SP_sandbag_14 489
#define SP_sandbag_15 490
#define SP_door_half 491
#define SP_autodoor_half 492
#define SP_bed_single_frame 493
#define SP_bed_single_blanket 494
#define SP_bed_double_frame 495
#define SP_bed_double_blanket 496
#define SP_bed_hospital_frame 497
#define SP_bed_hospital_blanket 498
#define SP_table_1x2 499
#define SP_table_2x2 500
#define SP_table_2x4 501
#define SP_stool 502
#define SP_chair 503
#define SP_armchair 504
#define SP_lamp 505
#define SP_torch 506
#define SP_sunlamp 507
#define SP_campfire 508
#define SP_bench_stove_fueled 509
#define SP_bench_stove_electric 510
#define SP_bench_smithy 511
#define SP_bench_butcher 512
#define SP_bench_tailor 513
#define SP_bench_machining 514
#define SP_bench_stonecutter 515
#define SP_bench_fabrication 516
#define SP_bench_druglab 517
#define SP_bench_research 518
#define SP_bench_research_hitech 519
#define SP_bench_comms 520
#define SP_spot_craft 521
#define SP_spot_butcher 522
#define SP_generator 523
#define SP_solar 524
#define SP_turbine_hub 525
#define SP_turbine_blade 526
#define SP_b_heater 527
#define SP_b_cooler 528
#define SP_b_vent 529
#define SP_b_pcooler 530
#define SP_b_battery 531
#define SP_b_switch 532
#define SP_b_turret_base 533
#define SP_b_turret_gun 534
#define SP_b_spiketrap 535
#define SP_b_horseshoes 536
#define SP_b_chess 537
#define SP_b_endtable 538
#define SP_b_plantpot 539
#define SP_b_plantpot_flowers 540
#define SP_b_droppod 541
#define SP_dresser 542
#define SP_grave 543
#define SP_grave_open 544
#define SP_billiards 545
#define SP_tv 546
#define SP_shelf 547
#define SP_hydroponics 548
#define SP_shipchunk 549
#define SP_COUNT 550
static const unsigned short SPR[SP_COUNT][4] = {
    {1108, 1246, 64, 64},
    {1176, 1246, 64, 64},
    {1244, 1246, 64, 64},
    {1312, 1246, 64, 64},
    {1380, 1246, 64, 64},
    {1448, 1246, 64, 64},
    {1516, 1246, 64, 64},
    {1584, 1246, 64, 64},
    {1652, 1246, 64, 64},
    {1720, 1246, 64, 64},
    {1788, 1246, 64, 64},
    {1856, 1246, 64, 64},
    {1924, 1246, 64, 64},
    {1992, 1246, 64, 64},
    {2060, 1246, 64, 64},
    {2128, 1246, 64, 64},
    {2196, 1246, 64, 64},
    {2264, 1246, 64, 64},
    {2332, 1246, 64, 64},
    {2400, 1246, 64, 64},
    {2468, 1246, 64, 64},
    {2536, 1246, 64, 64},
    {2604, 1246, 64, 64},
    {2672, 1246, 64, 64},
    {2740, 1246, 64, 64},
    {2808, 1246, 64, 64},
    {2876, 1246, 64, 64},
    {2944, 1246, 64, 64},
    {3012, 1246, 64, 64},
    {3080, 1246, 64, 64},
    {3148, 1246, 64, 64},
    {3216, 1246, 64, 64},
    {3284, 1246, 64, 64},
    {3352, 1246, 64, 64},
    {3420, 1246, 64, 64},
    {3488, 1246, 64, 64},
    {3556, 1246, 64, 64},
    {3624, 1246, 64, 64},
    {3692, 1246, 64, 64},
    {3760, 1246, 64, 64},
    {3828, 1246, 64, 64},
    {3896, 1246, 64, 64},
    {3964, 1246, 64, 64},
    {4032, 1246, 64, 64},
    {4, 1330, 64, 64},
    {72, 1330, 64, 64},
    {140, 1330, 64, 64},
    {208, 1330, 64, 64},
    {276, 1330, 64, 64},
    {344, 1330, 64, 64},
    {412, 1330, 64, 64},
    {480, 1330, 64, 64},
    {548, 1330, 64, 64},
    {616, 1330, 64, 64},
    {684, 1330, 64, 64},
    {752, 1330, 64, 64},
    {820, 1330, 64, 64},
    {888, 1330, 64, 64},
    {956, 1330, 64, 64},
    {1024, 1330, 64, 64},
    {1092, 1330, 64, 64},
    {2911, 1146, 64, 80},
    {2979, 1146, 64, 80},
    {3047, 1146, 64, 80},
    {3115, 1146, 64, 80},
    {1160, 1330, 64, 64},
    {2963, 450, 128, 128},
    {904, 1534, 64, 32},
    {1228, 1330, 64, 64},
    {1496, 1534, 8, 8},
    {1296, 1330, 64, 64},
    {1364, 1330, 64, 64},
    {1432, 1330, 64, 64},
    {1500, 1330, 64, 64},
    {1568, 1330, 64, 64},
    {1636, 1330, 64, 64},
    {1704, 1330, 64, 64},
    {1772, 1330, 64, 64},
    {1840, 1330, 64, 64},
    {1908, 1330, 64, 64},
    {1508, 1534, 32, 8},
    {1452, 1534, 40, 12},
    {3095, 450, 128, 128},
    {3493, 1466, 64, 48},
    {4, 4, 64, 256},
    {2670, 614, 96, 96},
    {2770, 614, 96, 96},
    {2870, 614, 96, 96},
    {2970, 614, 96, 96},
    {3070, 614, 96, 96},
    {3170, 614, 96, 96},
    {3270, 614, 96, 96},
    {3370, 614, 96, 96},
    {3470, 614, 96, 96},
    {3570, 614, 96, 96},
    {3670, 614, 96, 96},
    {3770, 614, 96, 96},
    {3870, 614, 96, 96},
    {3970, 614, 96, 96},
    {4, 746, 96, 96},
    {104, 746, 96, 96},
    {204, 746, 96, 96},
    {304, 746, 96, 96},
    {404, 746, 96, 96},
    {504, 746, 96, 96},
    {604, 746, 96, 96},
    {704, 746, 96, 96},
    {804, 746, 96, 96},
    {904, 746, 96, 96},
    {1004, 746, 96, 96},
    {1104, 746, 96, 96},
    {1204, 746, 96, 96},
    {1304, 746, 96, 96},
    {1404, 746, 96, 96},
    {1504, 746, 96, 96},
    {1604, 746, 96, 96},
    {1704, 746, 96, 96},
    {1804, 746, 96, 96},
    {1904, 746, 96, 96},
    {2004, 746, 96, 96},
    {2104, 746, 96, 96},
    {2204, 746, 96, 96},
    {2304, 746, 96, 96},
    {2404, 746, 96, 96},
    {2504, 746, 96, 96},
    {2604, 746, 96, 96},
    {2704, 746, 96, 96},
    {2804, 746, 96, 96},
    {2904, 746, 96, 96},
    {3004, 746, 96, 96},
    {3104, 746, 96, 96},
    {3204, 746, 96, 96},
    {3304, 746, 96, 96},
    {3404, 746, 96, 96},
    {3504, 746, 96, 96},
    {3604, 746, 96, 96},
    {3704, 746, 96, 96},
    {3804, 746, 96, 96},
    {3904, 746, 96, 96},
    {4, 846, 96, 96},
    {104, 846, 96, 96},
    {204, 846, 96, 96},
    {304, 846, 96, 96},
    {404, 846, 96, 96},
    {504, 846, 96, 96},
    {604, 846, 96, 96},
    {704, 846, 96, 96},
    {804, 846, 96, 96},
    {904, 846, 96, 96},
    {1004, 846, 96, 96},
    {1104, 846, 96, 96},
    {1204, 846, 96, 96},
    {1304, 846, 96, 96},
    {1404, 846, 96, 96},
    {1504, 846, 96, 96},
    {1604, 846, 96, 96},
    {1704, 846, 96, 96},
    {1804, 846, 96, 96},
    {1904, 846, 96, 96},
    {2004, 846, 96, 96},
    {2104, 846, 96, 96},
    {2204, 846, 96, 96},
    {2304, 846, 96, 96},
    {2404, 846, 96, 96},
    {2504, 846, 96, 96},
    {2604, 846, 96, 96},
    {2704, 846, 96, 96},
    {2804, 846, 96, 96},
    {2904, 846, 96, 96},
    {3004, 846, 96, 96},
    {3104, 846, 96, 96},
    {3204, 846, 96, 96},
    {3304, 846, 96, 96},
    {3404, 846, 96, 96},
    {3504, 846, 96, 96},
    {3604, 846, 96, 96},
    {3704, 846, 96, 96},
    {3804, 846, 96, 96},
    {3904, 846, 96, 96},
    {4, 946, 96, 96},
    {104, 946, 96, 96},
    {204, 946, 96, 96},
    {304, 946, 96, 96},
    {404, 946, 96, 96},
    {504, 946, 96, 96},
    {604, 946, 96, 96},
    {704, 946, 96, 96},
    {804, 946, 96, 96},
    {904, 946, 96, 96},
    {1004, 946, 96, 96},
    {1104, 946, 96, 96},
    {1204, 946, 96, 96},
    {1304, 946, 96, 96},
    {1404, 946, 96, 96},
    {1504, 946, 96, 96},
    {1604, 946, 96, 96},
    {1704, 946, 96, 96},
    {1804, 946, 96, 96},
    {1904, 946, 96, 96},
    {2004, 946, 96, 96},
    {2104, 946, 96, 96},
    {2204, 946, 96, 96},
    {2304, 946, 96, 96},
    {2404, 946, 96, 96},
    {2504, 946, 96, 96},
    {2604, 946, 96, 96},
    {2704, 946, 96, 96},
    {2804, 946, 96, 96},
    {2904, 946, 96, 96},
    {3004, 946, 96, 96},
    {3104, 946, 96, 96},
    {3204, 946, 96, 96},
    {3304, 946, 96, 96},
    {3404, 946, 96, 96},
    {3504, 946, 96, 96},
    {3604, 946, 96, 96},
    {3704, 946, 96, 96},
    {3804, 946, 96, 96},
    {3904, 946, 96, 96},
    {4, 1046, 96, 96},
    {104, 1046, 96, 96},
    {204, 1046, 96, 96},
    {304, 1046, 96, 96},
    {404, 1046, 96, 96},
    {504, 1046, 96, 96},
    {604, 1046, 96, 96},
    {704, 1046, 96, 96},
    {804, 1046, 96, 96},
    {904, 1046, 96, 96},
    {1004, 1046, 96, 96},
    {1104, 1046, 96, 96},
    {1204, 1046, 96, 96},
    {1304, 1046, 96, 96},
    {1404, 1046, 96, 96},
    {1504, 1046, 96, 96},
    {1604, 1046, 96, 96},
    {1704, 1046, 96, 96},
    {1804, 1046, 96, 96},
    {1904, 1046, 96, 96},
    {2004, 1046, 96, 96},
    {2104, 1046, 96, 96},
    {2204, 1046, 96, 96},
    {2304, 1046, 96, 96},
    {2404, 1046, 96, 96},
    {2504, 1046, 96, 96},
    {2604, 1046, 96, 96},
    {2704, 1046, 96, 96},
    {2804, 1046, 96, 96},
    {2904, 1046, 96, 96},
    {3004, 1046, 96, 96},
    {3104, 1046, 96, 96},
    {3204, 1046, 96, 96},
    {3304, 1046, 96, 96},
    {3404, 1046, 96, 96},
    {3504, 1046, 96, 96},
    {3604, 1046, 96, 96},
    {3704, 1046, 96, 96},
    {3804, 1046, 96, 96},
    {3904, 1046, 96, 96},
    {4, 1146, 96, 96},
    {104, 1146, 96, 96},
    {204, 1146, 96, 96},
    {304, 1146, 96, 96},
    {404, 1146, 96, 96},
    {504, 1146, 96, 96},
    {604, 1146, 96, 96},
    {704, 1146, 96, 96},
    {804, 1146, 96, 96},
    {904, 1146, 96, 96},
    {1004, 1146, 96, 96},
    {1104, 1146, 96, 96},
    {1204, 1146, 96, 96},
    {1304, 1146, 96, 96},
    {1404, 1146, 96, 96},
    {1504, 1146, 96, 96},
    {1604, 1146, 96, 96},
    {1704, 1146, 96, 96},
    {1804, 1146, 96, 96},
    {1904, 1146, 96, 96},
    {2004, 1146, 96, 96},
    {3561, 1466, 64, 40},
    {3629, 1466, 64, 40},
    {3697, 1466, 96, 40},
    {3797, 1466, 96, 40},
    {3897, 1466, 96, 40},
    {3997, 1466, 96, 40},
    {4, 1534, 96, 40},
    {104, 1534, 96, 40},
    {204, 1534, 96, 40},
    {304, 1534, 96, 40},
    {972, 1534, 64, 32},
    {404, 1534, 96, 40},
    {504, 1534, 96, 40},
    {604, 1534, 96, 40},
    {704, 1534, 96, 40},
    {804, 1534, 96, 40},
    {1638, 614, 112, 112},
    {1754, 614, 112, 112},
    {1870, 614, 112, 112},
    {1986, 614, 112, 112},
    {2102, 614, 112, 112},
    {2218, 614, 112, 112},
    {3906, 264, 160, 160},
    {4, 450, 160, 160},
    {168, 450, 160, 160},
    {1298, 450, 140, 140},
    {1442, 450, 140, 140},
    {1586, 450, 140, 140},
    {1034, 4, 216, 216},
    {1254, 4, 216, 216},
    {1474, 4, 216, 216},
    {864, 614, 125, 125},
    {993, 614, 125, 125},
    {1122, 614, 125, 125},
    {658, 1246, 74, 74},
    {736, 1246, 74, 74},
    {814, 1246, 74, 74},
    {3124, 1466, 62, 62},
    {3190, 1466, 62, 62},
    {3256, 1466, 62, 62},
    {1730, 450, 133, 133},
    {1867, 450, 133, 133},
    {2004, 450, 133, 133},
    {332, 450, 157, 157},
    {493, 450, 157, 157},
    {654, 450, 157, 157},
    {1950, 4, 208, 208},
    {2162, 4, 208, 208},
    {2374, 4, 208, 208},
    {3396, 264, 166, 166},
    {3566, 264, 166, 166},
    {3736, 264, 166, 166},
    {1251, 614, 125, 125},
    {1380, 614, 125, 125},
    {1509, 614, 125, 125},
    {4, 264, 182, 182},
    {190, 264, 182, 182},
    {376, 264, 182, 182},
    {2782, 4, 191, 191},
    {2977, 4, 191, 191},
    {3172, 4, 191, 191},
    {2141, 450, 133, 133},
    {2278, 450, 133, 133},
    {2415, 450, 133, 133},
    {2104, 1146, 91, 91},
    {2199, 1146, 91, 91},
    {2294, 1146, 91, 91},
    {2389, 1146, 83, 83},
    {2476, 1146, 83, 83},
    {2563, 1146, 83, 83},
    {562, 264, 182, 182},
    {748, 264, 182, 182},
    {934, 264, 182, 182},
    {2552, 450, 133, 133},
    {2689, 450, 133, 133},
    {2826, 450, 133, 133},
    {2334, 614, 108, 108},
    {2446, 614, 108, 108},
    {2558, 614, 108, 108},
    {412, 1246, 78, 78},
    {494, 1246, 78, 78},
    {576, 1246, 78, 78},
    {272, 4, 250, 250},
    {526, 4, 250, 250},
    {780, 4, 250, 250},
    {815, 450, 157, 157},
    {976, 450, 157, 157},
    {1137, 450, 157, 157},
    {3322, 1466, 53, 53},
    {3379, 1466, 53, 53},
    {3436, 1466, 53, 53},
    {3367, 4, 191, 191},
    {3562, 4, 191, 191},
    {3757, 4, 191, 191},
    {892, 1246, 68, 68},
    {964, 1246, 68, 68},
    {1036, 1246, 68, 68},
    {2650, 1146, 83, 83},
    {2737, 1146, 83, 83},
    {2824, 1146, 83, 83},
    {1976, 1330, 64, 64},
    {2044, 1330, 64, 64},
    {2112, 1330, 64, 64},
    {2180, 1330, 64, 64},
    {2248, 1330, 64, 64},
    {3183, 1146, 80, 80},
    {3267, 1146, 80, 80},
    {3351, 1146, 80, 80},
    {3435, 1146, 80, 80},
    {3519, 1146, 80, 80},
    {3603, 1146, 80, 80},
    {3687, 1146, 80, 80},
    {3771, 1146, 80, 80},
    {2316, 1330, 64, 64},
    {2384, 1330, 64, 64},
    {3855, 1146, 64, 80},
    {3923, 1146, 64, 80},
    {3991, 1146, 64, 80},
    {4, 1246, 64, 80},
    {72, 1246, 64, 80},
    {140, 1246, 64, 80},
    {208, 1246, 64, 80},
    {276, 1246, 64, 80},
    {344, 1246, 64, 80},
    {1120, 264, 128, 176},
    {1694, 4, 124, 212},
    {1252, 264, 128, 176},
    {1384, 264, 128, 176},
    {1516, 264, 128, 176},
    {1648, 264, 128, 176},
    {1780, 264, 164, 176},
    {1948, 264, 128, 176},
    {2080, 264, 124, 176},
    {2208, 264, 128, 176},
    {2340, 264, 128, 176},
    {2472, 264, 128, 176},
    {2604, 264, 128, 176},
    {2736, 264, 128, 176},
    {1822, 4, 124, 212},
    {2868, 264, 128, 176},
    {3000, 264, 128, 176},
    {3132, 264, 128, 176},
    {3264, 264, 128, 176},
    {2452, 1330, 64, 64},
    {2520, 1330, 64, 64},
    {2588, 1330, 64, 64},
    {2656, 1330, 64, 64},
    {2724, 1330, 64, 64},
    {2792, 1330, 64, 64},
    {2860, 1330, 64, 64},
    {2928, 1330, 64, 64},
    {2996, 1330, 64, 64},
    {3064, 1330, 64, 64},
    {3132, 1330, 64, 64},
    {3200, 1330, 64, 64},
    {3268, 1330, 64, 64},
    {3336, 1330, 64, 64},
    {3404, 1330, 64, 64},
    {3472, 1330, 64, 64},
    {3540, 1330, 64, 64},
    {3608, 1330, 64, 64},
    {3676, 1330, 64, 64},
    {3744, 1330, 64, 64},
    {3812, 1330, 64, 64},
    {3880, 1330, 64, 64},
    {3948, 1330, 64, 64},
    {4016, 1330, 64, 64},
    {4, 1398, 64, 64},
    {72, 1398, 64, 64},
    {140, 1398, 64, 64},
    {208, 1398, 64, 64},
    {276, 1398, 64, 64},
    {344, 1398, 64, 64},
    {412, 1398, 64, 64},
    {480, 1398, 64, 64},
    {548, 1398, 64, 64},
    {616, 1398, 64, 64},
    {684, 1398, 64, 64},
    {3227, 450, 128, 128},
    {752, 1398, 64, 64},
    {820, 1398, 64, 64},
    {888, 1398, 64, 64},
    {956, 1398, 64, 64},
    {1024, 1398, 64, 64},
    {1092, 1398, 64, 64},
    {1160, 1398, 64, 64},
    {1228, 1398, 64, 64},
    {1296, 1398, 64, 64},
    {1364, 1398, 64, 64},
    {1432, 1398, 64, 64},
    {1500, 1398, 64, 64},
    {1568, 1398, 64, 64},
    {1636, 1398, 64, 64},
    {1704, 1398, 64, 64},
    {1772, 1398, 64, 64},
    {1840, 1398, 64, 64},
    {1908, 1398, 64, 64},
    {1976, 1398, 64, 64},
    {2044, 1398, 64, 64},
    {2112, 1398, 64, 64},
    {2180, 1398, 64, 64},
    {2248, 1398, 64, 64},
    {2316, 1398, 64, 64},
    {2384, 1398, 64, 64},
    {2452, 1398, 64, 64},
    {2520, 1398, 64, 64},
    {2588, 1398, 64, 64},
    {2656, 1398, 64, 64},
    {2724, 1398, 64, 64},
    {2792, 1398, 64, 64},
    {2860, 1398, 64, 64},
    {1040, 1534, 40, 30},
    {1084, 1534, 40, 30},
    {3359, 450, 64, 128},
    {3427, 450, 64, 128},
    {3495, 450, 128, 128},
    {3627, 450, 128, 128},
    {3759, 450, 64, 128},
    {3827, 450, 64, 128},
    {3895, 450, 64, 128},
    {3963, 450, 128, 128},
    {72, 4, 128, 256},
    {2928, 1398, 64, 64},
    {2996, 1398, 64, 64},
    {3064, 1398, 64, 64},
    {3132, 1398, 64, 64},
    {3200, 1398, 64, 64},
    {3268, 1398, 64, 64},
    {3336, 1398, 64, 64},
    {3404, 1398, 192, 64},
    {3600, 1398, 192, 64},
    {3796, 1398, 192, 64},
    {4, 1466, 192, 64},
    {200, 1466, 192, 64},
    {396, 1466, 192, 64},
    {592, 1466, 192, 64},
    {788, 1466, 192, 64},
    {984, 1466, 192, 64},
    {1180, 1466, 192, 64},
    {4, 614, 192, 128},
    {1376, 1466, 192, 64},
    {1572, 1466, 64, 64},
    {1640, 1466, 64, 64},
    {200, 614, 128, 128},
    {2586, 4, 192, 192},
    {1708, 1466, 64, 64},
    {1128, 1534, 320, 20},
    {1776, 1466, 64, 64},
    {1844, 1466, 64, 64},
    {1912, 1466, 64, 64},
    {1980, 1466, 64, 64},
    {332, 614, 64, 128},
    {2048, 1466, 64, 64},
    {2116, 1466, 64, 64},
    {2184, 1466, 64, 64},
    {2252, 1466, 64, 64},
    {2320, 1466, 64, 64},
    {2388, 1466, 64, 64},
    {2456, 1466, 64, 64},
    {2524, 1466, 64, 64},
    {2592, 1466, 64, 64},
    {2660, 1466, 64, 64},
    {2728, 1466, 128, 64},
    {400, 614, 64, 128},
    {468, 614, 64, 128},
    {536, 614, 192, 128},
    {2860, 1466, 128, 64},
    {2992, 1466, 128, 64},
    {204, 4, 64, 256},
    {732, 614, 128, 128},
};
#endif
