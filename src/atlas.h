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
    {1782, 1060, 64, 64},
    {1850, 1060, 64, 64},
    {1918, 1060, 64, 64},
    {1986, 1060, 64, 64},
    {2054, 1060, 64, 64},
    {2122, 1060, 64, 64},
    {2190, 1060, 64, 64},
    {2258, 1060, 64, 64},
    {2326, 1060, 64, 64},
    {2394, 1060, 64, 64},
    {2462, 1060, 64, 64},
    {2530, 1060, 64, 64},
    {2598, 1060, 64, 64},
    {2666, 1060, 64, 64},
    {2734, 1060, 64, 64},
    {2802, 1060, 64, 64},
    {2870, 1060, 64, 64},
    {2938, 1060, 64, 64},
    {3006, 1060, 64, 64},
    {3074, 1060, 64, 64},
    {3142, 1060, 64, 64},
    {3210, 1060, 64, 64},
    {3278, 1060, 64, 64},
    {3346, 1060, 64, 64},
    {3414, 1060, 64, 64},
    {3482, 1060, 64, 64},
    {3550, 1060, 64, 64},
    {3618, 1060, 64, 64},
    {3686, 1060, 64, 64},
    {3754, 1060, 64, 64},
    {3822, 1060, 64, 64},
    {3890, 1060, 64, 64},
    {3958, 1060, 64, 64},
    {4026, 1060, 64, 64},
    {4, 1144, 64, 64},
    {72, 1144, 64, 64},
    {140, 1144, 64, 64},
    {208, 1144, 64, 64},
    {276, 1144, 64, 64},
    {344, 1144, 64, 64},
    {412, 1144, 64, 64},
    {480, 1144, 64, 64},
    {548, 1144, 64, 64},
    {616, 1144, 64, 64},
    {684, 1144, 64, 64},
    {752, 1144, 64, 64},
    {820, 1144, 64, 64},
    {888, 1144, 64, 64},
    {956, 1144, 64, 64},
    {1024, 1144, 64, 64},
    {1092, 1144, 64, 64},
    {1160, 1144, 64, 64},
    {1228, 1144, 64, 64},
    {1296, 1144, 64, 64},
    {1364, 1144, 64, 64},
    {1432, 1144, 64, 64},
    {1500, 1144, 64, 64},
    {1568, 1144, 64, 64},
    {1636, 1144, 64, 64},
    {1704, 1144, 64, 64},
    {1772, 1144, 64, 64},
    {4, 1060, 64, 80},
    {72, 1060, 64, 80},
    {140, 1060, 64, 80},
    {208, 1060, 64, 80},
    {1840, 1144, 64, 64},
    {2758, 264, 128, 128},
    {2474, 1348, 64, 32},
    {1908, 1144, 64, 64},
    {3066, 1348, 8, 8},
    {1976, 1144, 64, 64},
    {2044, 1144, 64, 64},
    {2112, 1144, 64, 64},
    {2180, 1144, 64, 64},
    {2248, 1144, 64, 64},
    {2316, 1144, 64, 64},
    {2384, 1144, 64, 64},
    {2452, 1144, 64, 64},
    {2520, 1144, 64, 64},
    {2588, 1144, 64, 64},
    {3078, 1348, 32, 8},
    {3022, 1348, 40, 12},
    {2890, 264, 128, 128},
    {679, 1348, 64, 48},
    {4, 4, 64, 256},
    {3800, 428, 96, 96},
    {3900, 428, 96, 96},
    {4000, 428, 96, 96},
    {4, 560, 96, 96},
    {104, 560, 96, 96},
    {204, 560, 96, 96},
    {304, 560, 96, 96},
    {404, 560, 96, 96},
    {504, 560, 96, 96},
    {604, 560, 96, 96},
    {704, 560, 96, 96},
    {804, 560, 96, 96},
    {904, 560, 96, 96},
    {1004, 560, 96, 96},
    {1104, 560, 96, 96},
    {1204, 560, 96, 96},
    {1304, 560, 96, 96},
    {1404, 560, 96, 96},
    {1504, 560, 96, 96},
    {1604, 560, 96, 96},
    {1704, 560, 96, 96},
    {1804, 560, 96, 96},
    {1904, 560, 96, 96},
    {2004, 560, 96, 96},
    {2104, 560, 96, 96},
    {2204, 560, 96, 96},
    {2304, 560, 96, 96},
    {2404, 560, 96, 96},
    {2504, 560, 96, 96},
    {2604, 560, 96, 96},
    {2704, 560, 96, 96},
    {2804, 560, 96, 96},
    {2904, 560, 96, 96},
    {3004, 560, 96, 96},
    {3104, 560, 96, 96},
    {3204, 560, 96, 96},
    {3304, 560, 96, 96},
    {3404, 560, 96, 96},
    {3504, 560, 96, 96},
    {3604, 560, 96, 96},
    {3704, 560, 96, 96},
    {3804, 560, 96, 96},
    {3904, 560, 96, 96},
    {4, 660, 96, 96},
    {104, 660, 96, 96},
    {204, 660, 96, 96},
    {304, 660, 96, 96},
    {404, 660, 96, 96},
    {504, 660, 96, 96},
    {604, 660, 96, 96},
    {704, 660, 96, 96},
    {804, 660, 96, 96},
    {904, 660, 96, 96},
    {1004, 660, 96, 96},
    {1104, 660, 96, 96},
    {1204, 660, 96, 96},
    {1304, 660, 96, 96},
    {1404, 660, 96, 96},
    {1504, 660, 96, 96},
    {1604, 660, 96, 96},
    {1704, 660, 96, 96},
    {1804, 660, 96, 96},
    {1904, 660, 96, 96},
    {2004, 660, 96, 96},
    {2104, 660, 96, 96},
    {2204, 660, 96, 96},
    {2304, 660, 96, 96},
    {2404, 660, 96, 96},
    {2504, 660, 96, 96},
    {2604, 660, 96, 96},
    {2704, 660, 96, 96},
    {2804, 660, 96, 96},
    {2904, 660, 96, 96},
    {3004, 660, 96, 96},
    {3104, 660, 96, 96},
    {3204, 660, 96, 96},
    {3304, 660, 96, 96},
    {3404, 660, 96, 96},
    {3504, 660, 96, 96},
    {3604, 660, 96, 96},
    {3704, 660, 96, 96},
    {3804, 660, 96, 96},
    {3904, 660, 96, 96},
    {4, 760, 96, 96},
    {104, 760, 96, 96},
    {204, 760, 96, 96},
    {304, 760, 96, 96},
    {404, 760, 96, 96},
    {504, 760, 96, 96},
    {604, 760, 96, 96},
    {704, 760, 96, 96},
    {804, 760, 96, 96},
    {904, 760, 96, 96},
    {1004, 760, 96, 96},
    {1104, 760, 96, 96},
    {1204, 760, 96, 96},
    {1304, 760, 96, 96},
    {1404, 760, 96, 96},
    {1504, 760, 96, 96},
    {1604, 760, 96, 96},
    {1704, 760, 96, 96},
    {1804, 760, 96, 96},
    {1904, 760, 96, 96},
    {2004, 760, 96, 96},
    {2104, 760, 96, 96},
    {2204, 760, 96, 96},
    {2304, 760, 96, 96},
    {2404, 760, 96, 96},
    {2504, 760, 96, 96},
    {2604, 760, 96, 96},
    {2704, 760, 96, 96},
    {2804, 760, 96, 96},
    {2904, 760, 96, 96},
    {3004, 760, 96, 96},
    {3104, 760, 96, 96},
    {3204, 760, 96, 96},
    {3304, 760, 96, 96},
    {3404, 760, 96, 96},
    {3504, 760, 96, 96},
    {3604, 760, 96, 96},
    {3704, 760, 96, 96},
    {3804, 760, 96, 96},
    {3904, 760, 96, 96},
    {4, 860, 96, 96},
    {104, 860, 96, 96},
    {204, 860, 96, 96},
    {304, 860, 96, 96},
    {404, 860, 96, 96},
    {504, 860, 96, 96},
    {604, 860, 96, 96},
    {704, 860, 96, 96},
    {804, 860, 96, 96},
    {904, 860, 96, 96},
    {1004, 860, 96, 96},
    {1104, 860, 96, 96},
    {1204, 860, 96, 96},
    {1304, 860, 96, 96},
    {1404, 860, 96, 96},
    {1504, 860, 96, 96},
    {1604, 860, 96, 96},
    {1704, 860, 96, 96},
    {1804, 860, 96, 96},
    {1904, 860, 96, 96},
    {2004, 860, 96, 96},
    {2104, 860, 96, 96},
    {2204, 860, 96, 96},
    {2304, 860, 96, 96},
    {2404, 860, 96, 96},
    {2504, 860, 96, 96},
    {2604, 860, 96, 96},
    {2704, 860, 96, 96},
    {2804, 860, 96, 96},
    {2904, 860, 96, 96},
    {3004, 860, 96, 96},
    {3104, 860, 96, 96},
    {3204, 860, 96, 96},
    {3304, 860, 96, 96},
    {3404, 860, 96, 96},
    {3504, 860, 96, 96},
    {3604, 860, 96, 96},
    {3704, 860, 96, 96},
    {3804, 860, 96, 96},
    {3904, 860, 96, 96},
    {4, 960, 96, 96},
    {104, 960, 96, 96},
    {204, 960, 96, 96},
    {304, 960, 96, 96},
    {404, 960, 96, 96},
    {504, 960, 96, 96},
    {604, 960, 96, 96},
    {704, 960, 96, 96},
    {804, 960, 96, 96},
    {904, 960, 96, 96},
    {1004, 960, 96, 96},
    {1104, 960, 96, 96},
    {1204, 960, 96, 96},
    {1304, 960, 96, 96},
    {1404, 960, 96, 96},
    {1504, 960, 96, 96},
    {1604, 960, 96, 96},
    {1704, 960, 96, 96},
    {1804, 960, 96, 96},
    {1904, 960, 96, 96},
    {2004, 960, 96, 96},
    {2104, 960, 96, 96},
    {2204, 960, 96, 96},
    {2304, 960, 96, 96},
    {2404, 960, 96, 96},
    {2504, 960, 96, 96},
    {2604, 960, 96, 96},
    {2704, 960, 96, 96},
    {2804, 960, 96, 96},
    {2904, 960, 96, 96},
    {3004, 960, 96, 96},
    {3104, 960, 96, 96},
    {1038, 1348, 64, 40},
    {1106, 1348, 64, 40},
    {1174, 1348, 96, 40},
    {1274, 1348, 96, 40},
    {1374, 1348, 96, 40},
    {1474, 1348, 96, 40},
    {1574, 1348, 96, 40},
    {1674, 1348, 96, 40},
    {1774, 1348, 96, 40},
    {1874, 1348, 96, 40},
    {2542, 1348, 64, 32},
    {1974, 1348, 96, 40},
    {2074, 1348, 96, 40},
    {2174, 1348, 96, 40},
    {2274, 1348, 96, 40},
    {2374, 1348, 96, 40},
    {1814, 428, 112, 112},
    {1930, 428, 112, 112},
    {2046, 428, 112, 112},
    {2162, 428, 112, 112},
    {2278, 428, 112, 112},
    {2394, 428, 112, 112},
    {4, 264, 160, 160},
    {168, 264, 160, 160},
    {332, 264, 160, 160},
    {2510, 428, 108, 108},
    {2622, 428, 108, 108},
    {2734, 428, 108, 108},
    {3468, 4, 166, 166},
    {3638, 4, 166, 166},
    {3808, 4, 166, 166},
    {3204, 960, 96, 96},
    {3304, 960, 96, 96},
    {3404, 960, 96, 96},
    {328, 1348, 57, 57},
    {389, 1348, 57, 57},
    {450, 1348, 57, 57},
    {747, 1348, 48, 48},
    {799, 1348, 48, 48},
    {851, 1348, 48, 48},
    {2846, 428, 102, 102},
    {2952, 428, 102, 102},
    {3058, 428, 102, 102},
    {1064, 428, 121, 121},
    {1189, 428, 121, 121},
    {1314, 428, 121, 121},
    {496, 264, 160, 160},
    {660, 264, 160, 160},
    {824, 264, 160, 160},
    {3022, 264, 128, 128},
    {3154, 264, 128, 128},
    {3286, 264, 128, 128},
    {3504, 960, 96, 96},
    {3604, 960, 96, 96},
    {3704, 960, 96, 96},
    {1894, 264, 140, 140},
    {2038, 264, 140, 140},
    {2182, 264, 140, 140},
    {988, 264, 147, 147},
    {1139, 264, 147, 147},
    {1290, 264, 147, 147},
    {3164, 428, 102, 102},
    {3270, 428, 102, 102},
    {3376, 428, 102, 102},
    {1560, 1060, 70, 70},
    {1634, 1060, 70, 70},
    {1708, 1060, 70, 70},
    {2656, 1144, 64, 64},
    {2724, 1144, 64, 64},
    {2792, 1144, 64, 64},
    {2326, 264, 140, 140},
    {2470, 264, 140, 140},
    {2614, 264, 140, 140},
    {3482, 428, 102, 102},
    {3588, 428, 102, 102},
    {3694, 428, 102, 102},
    {3804, 960, 83, 83},
    {3891, 960, 83, 83},
    {3978, 960, 83, 83},
    {136, 1348, 60, 60},
    {200, 1348, 60, 60},
    {264, 1348, 60, 60},
    {272, 4, 192, 192},
    {468, 4, 192, 192},
    {664, 4, 192, 192},
    {1439, 428, 121, 121},
    {1564, 428, 121, 121},
    {1689, 428, 121, 121},
    {903, 1348, 41, 41},
    {948, 1348, 41, 41},
    {993, 1348, 41, 41},
    {1441, 264, 147, 147},
    {1592, 264, 147, 147},
    {1743, 264, 147, 147},
    {511, 1348, 52, 52},
    {567, 1348, 52, 52},
    {623, 1348, 52, 52},
    {2860, 1144, 64, 64},
    {2928, 1144, 64, 64},
    {2996, 1144, 64, 64},
    {3064, 1144, 64, 64},
    {3132, 1144, 64, 64},
    {3200, 1144, 64, 64},
    {3268, 1144, 64, 64},
    {3336, 1144, 64, 64},
    {276, 1060, 80, 80},
    {360, 1060, 80, 80},
    {444, 1060, 80, 80},
    {528, 1060, 80, 80},
    {612, 1060, 80, 80},
    {696, 1060, 80, 80},
    {780, 1060, 80, 80},
    {864, 1060, 80, 80},
    {3404, 1144, 64, 64},
    {3472, 1144, 64, 64},
    {948, 1060, 64, 80},
    {1016, 1060, 64, 80},
    {1084, 1060, 64, 80},
    {1152, 1060, 64, 80},
    {1220, 1060, 64, 80},
    {1288, 1060, 64, 80},
    {1356, 1060, 64, 80},
    {1424, 1060, 64, 80},
    {1492, 1060, 64, 80},
    {1056, 4, 128, 176},
    {1188, 4, 96, 176},
    {1288, 4, 128, 176},
    {1420, 4, 128, 176},
    {1552, 4, 128, 176},
    {1684, 4, 128, 176},
    {1816, 4, 128, 176},
    {1948, 4, 128, 176},
    {2080, 4, 96, 176},
    {2180, 4, 128, 176},
    {2312, 4, 128, 176},
    {2444, 4, 128, 176},
    {2576, 4, 128, 176},
    {2708, 4, 128, 176},
    {2840, 4, 96, 176},
    {2940, 4, 128, 176},
    {3072, 4, 128, 176},
    {3204, 4, 128, 176},
    {3336, 4, 128, 176},
    {3540, 1144, 64, 64},
    {3608, 1144, 64, 64},
    {3676, 1144, 64, 64},
    {3744, 1144, 64, 64},
    {3812, 1144, 64, 64},
    {3880, 1144, 64, 64},
    {3948, 1144, 64, 64},
    {4016, 1144, 64, 64},
    {4, 1212, 64, 64},
    {72, 1212, 64, 64},
    {140, 1212, 64, 64},
    {208, 1212, 64, 64},
    {276, 1212, 64, 64},
    {344, 1212, 64, 64},
    {412, 1212, 64, 64},
    {480, 1212, 64, 64},
    {548, 1212, 64, 64},
    {616, 1212, 64, 64},
    {684, 1212, 64, 64},
    {752, 1212, 64, 64},
    {820, 1212, 64, 64},
    {888, 1212, 64, 64},
    {956, 1212, 64, 64},
    {1024, 1212, 64, 64},
    {1092, 1212, 64, 64},
    {1160, 1212, 64, 64},
    {1228, 1212, 64, 64},
    {1296, 1212, 64, 64},
    {1364, 1212, 64, 64},
    {1432, 1212, 64, 64},
    {1500, 1212, 64, 64},
    {1568, 1212, 64, 64},
    {1636, 1212, 64, 64},
    {1704, 1212, 64, 64},
    {1772, 1212, 64, 64},
    {3418, 264, 128, 128},
    {1840, 1212, 64, 64},
    {1908, 1212, 64, 64},
    {1976, 1212, 64, 64},
    {2044, 1212, 64, 64},
    {2112, 1212, 64, 64},
    {2180, 1212, 64, 64},
    {2248, 1212, 64, 64},
    {2316, 1212, 64, 64},
    {2384, 1212, 64, 64},
    {2452, 1212, 64, 64},
    {2520, 1212, 64, 64},
    {2588, 1212, 64, 64},
    {2656, 1212, 64, 64},
    {2724, 1212, 64, 64},
    {2792, 1212, 64, 64},
    {2860, 1212, 64, 64},
    {2928, 1212, 64, 64},
    {2996, 1212, 64, 64},
    {3064, 1212, 64, 64},
    {3132, 1212, 64, 64},
    {3200, 1212, 64, 64},
    {3268, 1212, 64, 64},
    {3336, 1212, 64, 64},
    {3404, 1212, 64, 64},
    {3472, 1212, 64, 64},
    {3540, 1212, 64, 64},
    {3608, 1212, 64, 64},
    {3676, 1212, 64, 64},
    {3744, 1212, 64, 64},
    {3812, 1212, 64, 64},
    {3880, 1212, 64, 64},
    {3948, 1212, 64, 64},
    {2610, 1348, 40, 30},
    {2654, 1348, 40, 30},
    {3550, 264, 64, 128},
    {3618, 264, 64, 128},
    {3686, 264, 128, 128},
    {3818, 264, 128, 128},
    {3950, 264, 64, 128},
    {4018, 264, 64, 128},
    {4, 428, 64, 128},
    {72, 428, 128, 128},
    {72, 4, 128, 256},
    {4016, 1212, 64, 64},
    {4, 1280, 64, 64},
    {72, 1280, 64, 64},
    {140, 1280, 64, 64},
    {208, 1280, 64, 64},
    {276, 1280, 64, 64},
    {344, 1280, 64, 64},
    {412, 1280, 192, 64},
    {608, 1280, 192, 64},
    {804, 1280, 192, 64},
    {1000, 1280, 192, 64},
    {1196, 1280, 192, 64},
    {1392, 1280, 192, 64},
    {1588, 1280, 192, 64},
    {1784, 1280, 192, 64},
    {1980, 1280, 192, 64},
    {2176, 1280, 192, 64},
    {204, 428, 192, 128},
    {2372, 1280, 192, 64},
    {2568, 1280, 64, 64},
    {2636, 1280, 64, 64},
    {400, 428, 128, 128},
    {860, 4, 192, 192},
    {2704, 1280, 64, 64},
    {2698, 1348, 320, 20},
    {2772, 1280, 64, 64},
    {2840, 1280, 64, 64},
    {2908, 1280, 64, 64},
    {2976, 1280, 64, 64},
    {532, 428, 64, 128},
    {3044, 1280, 64, 64},
    {3112, 1280, 64, 64},
    {3180, 1280, 64, 64},
    {3248, 1280, 64, 64},
    {3316, 1280, 64, 64},
    {3384, 1280, 64, 64},
    {3452, 1280, 64, 64},
    {3520, 1280, 64, 64},
    {3588, 1280, 64, 64},
    {3656, 1280, 64, 64},
    {3724, 1280, 128, 64},
    {600, 428, 64, 128},
    {668, 428, 64, 128},
    {736, 428, 192, 128},
    {3856, 1280, 128, 64},
    {4, 1348, 128, 64},
    {204, 4, 64, 256},
    {932, 428, 128, 128},
};
#endif
