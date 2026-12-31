#pragma once
// Auto-generated from th123a.dat + th123c.dat spellcard.cv1 (all 20 playable characters)
// Pure ASCII with CP932 Shift-JIS escapes.

constexpr MenuPageSpec kCharSpec_reimu = {
	16,
	{{
		makeSkillItem("\x94\x8E\x97\xED\x83\x41\x83\x7E\x83\x85\x83\x8C\x83\x62\x83\x67", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x97\x64\x89\xF6\x83\x6F\x83\x58\x83\x5E\x81\x5B", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x8A\x67\x8E\x55\x83\x41\x83\x7E\x83\x85\x83\x8C\x83\x62\x83\x67", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x8F\xB8\x93\x56\x8B\x72", 0, true , 1,  3, false), // id=103 cmd=623
		makeSkillItem("\x8F\xB4\x92\x6E\x8F\xB8\x93\x56\x8B\x72", 0, false, 1,  7, true ), // id=107 cmd=623
		makeSkillItem("\x89\x4A\x8C\xEE\x8B\x46\x82\xE8", 0, false, 1, 11, true ), // id=111 cmd=623
		makeSkillItem("\x8C\x78\x90\xC1\x90\x77", 0, true , 2,  1, false), // id=101 cmd=214
		makeSkillItem("\x8C\x71\x94\x9B\x90\x77", 0, false, 2,  5, true ), // id=105 cmd=214
		makeSkillItem("\x8F\xED\x92\x75\x90\x77", 0, false, 2,  9, true ), // id=109 cmd=214
		makeSkillItem("\x88\x9F\x8B\xF3\x8C\x8A", 0, true , 3,  2, false), // id=102 cmd=421
		makeSkillItem("\x95\x95\x96\x82\x88\x9F\x8B\xF3\x8C\x8A", 0, false, 3,  6, true ), // id=106 cmd=421
		makeSkillItem("\x99\x8B\x93\xDF\x88\x9F\x8B\xF3\x8C\x8A", 0, false, 3, 10, true ), // id=110 cmd=421
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_marisa = {
	16,
	{{
		makeSkillItem("\x83\x81\x83\x65\x83\x49\x83\x6A\x83\x62\x83\x4E\x83\x66\x83\x75\x83\x8A", 0, true , 0,  3, false), // id=103 cmd=236
		makeSkillItem("\x83\x69\x83\x8D\x81\x5B\x83\x58\x83\x70\x81\x5B\x83\x4E", 0, false, 0,  7, true ), // id=107 cmd=236
		makeSkillItem("\x83\x4F\x83\x8A\x81\x5B\x83\x93\x83\x58\x83\x76\x83\x8C\x83\x62\x83\x68", 0, false, 0, 11, true ), // id=111 cmd=236
		makeSkillItem("\x83\x7E\x83\x41\x83\x59\x83\x7D\x83\x58\x83\x45\x83\x42\x81\x5B\x83\x76", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x83\x6F\x83\x58\x83\x4C\x81\x5B\x83\x58\x83\x45\x83\x42\x81\x5B\x83\x70\x81\x5B", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x83\x58\x83\x65\x83\x89\x83\x7E\x83\x54\x83\x43\x83\x8B", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x83\x45\x83\x42\x83\x62\x83\x60\x83\x8C\x83\x43\x83\x89\x83\x43\x83\x93", 0, true , 2,  0, false), // id=100 cmd=214
		makeSkillItem("\x83\x89\x83\x57\x83\x41\x83\x8B\x83\x58\x83\x67\x83\x89\x83\x43\x83\x4E", 0, false, 2,  4, true ), // id=104 cmd=214
		makeSkillItem("\x83\x41\x83\x62\x83\x76\x83\x58\x83\x45\x83\x42\x81\x5B\x83\x76", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x83\x4F\x83\x89\x83\x45\x83\x93\x83\x68\x83\x58\x83\x5E\x81\x5B\x83\x5F\x83\x58\x83\x67", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x83\x66\x83\x72\x83\x8B\x83\x5F\x83\x80\x83\x67\x81\x5B\x83\x60", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x83\x7D\x83\x57\x83\x4A\x83\x8B\x8E\x59\x94\x70\x8D\xC4\x97\x98\x97\x70\x83\x7B\x83\x80", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_sakuya = {
	17,
	{{
		makeSkillItem("\x83\x7D\x83\x57\x83\x62\x83\x4E\x83\x58\x83\x5E\x81\x5B\x83\x5C\x81\x5B\x83\x68", 0, true , 0,  2, false), // id=102 cmd=236
		makeSkillItem("\x97\xA3\x8C\x95\x82\xCC\x8C\xA9", 0, false, 0,  6, true ), // id=106 cmd=236
		makeSkillItem("\x83\x70\x83\x89\x83\x8C\x83\x8B\x83\x75\x83\x8C\x81\x5B\x83\x93", 0, false, 0, 10, true ), // id=110 cmd=236
		makeSkillItem("\x83\x4E\x83\x8D\x81\x5B\x83\x58\x83\x41\x83\x62\x83\x76\x83\x7D\x83\x57\x83\x62\x83\x4E", 0, true , 1,  0, false), // id=100 cmd=623
		makeSkillItem("\x83\x76\x83\x8D\x83\x79\x83\x8A\x83\x93\x83\x4F\x83\x56\x83\x8B\x83\x6F\x81\x5B", 0, false, 1,  4, true ), // id=104 cmd=623
		makeSkillItem("\x83\x5F\x83\x93\x83\x56\x83\x93\x83\x4F\x83\x58\x83\x5E\x81\x5B\x83\x5C\x81\x5B\x83\x68", 0, false, 1,  8, true ), // id=108 cmd=623
		makeSkillItem("\x83\x6F\x83\x45\x83\x93\x83\x58\x83\x6D\x81\x5B\x83\x6F\x83\x45\x83\x93\x83\x58", 0, true , 2,  1, false), // id=101 cmd=214
		makeSkillItem("\x83\x58\x83\x4E\x83\x45\x83\x46\x83\x41\x83\x8A\x83\x52\x83\x56\x83\x46", 0, false, 2,  5, true ), // id=105 cmd=214
		makeSkillItem("\x83\x7E\x83\x58\x83\x66\x83\x42\x83\x8C\x83\x4E\x83\x56\x83\x87\x83\x93", 0, false, 2,  9, true ), // id=109 cmd=214
		makeSkillItem("\x83\x6F\x83\x6A\x83\x56\x83\x93\x83\x4F\x83\x47\x83\x75\x83\x8A\x83\x56\x83\x93\x83\x4F", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x83\x70\x81\x5B\x83\x74\x83\x46\x83\x4E\x83\x67\x83\x81\x83\x43\x83\x68", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x83\x5E\x83\x43\x83\x80\x83\x70\x83\x89\x83\x68\x83\x62\x83\x4E\x83\x58", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeOptionsItem(kInfPrivateSqShiftJIS, kOnOffOptionsShiftJIS,         2, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_alice = {
	16,
	{{
		makeSkillItem("\x90\x6C\x8C\x60\x91\x80\x91\x6E", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x90\x6C\x8C\x60\x8B\x41\x91\x83", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x90\x6C\x8C\x60\x95\x9A\x95\xBA", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x90\x6C\x8C\x60\x96\xB3\x91\x80", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x90\x6C\x8C\x60\x89\xCE\x91\x92", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x91\xE5\x8D\x5D\x8C\xCB\x94\x9A\x96\xF2\x82\xA9\x82\xE7\x82\xAD\x82\xE8\x90\x6C\x8C\x60", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x90\x6C\x8C\x60\x92\x75\x91\x80", 0, true , 2,  2, false), // id=102 cmd=214
		makeSkillItem("\x90\x6C\x8C\x60\x90\xE7\x91\x84", 0, false, 2,  6, true ), // id=106 cmd=214
		makeSkillItem("\x90\x6C\x8C\x60\x8B\x7C\x95\xBA", 0, false, 2, 10, true ), // id=110 cmd=214
		makeSkillItem("\x90\x6C\x8C\x60\x90\x55\x8B\x4E", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x90\x6C\x8C\x60\x82\x72\x82\x6F", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x83\x56\x81\x5B\x83\x4A\x81\x5B\x83\x8F\x83\x43\x83\x84\x81\x5B", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_patchouli = {
	20,
	{{
		makeSkillItem("\x83\x54\x83\x7D\x81\x5B\x83\x8C\x83\x62\x83\x68", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x83\x54\x83\x7D\x81\x5B\x83\x74\x83\x8C\x83\x43\x83\x80", 0, false, 0,  5, true ), // id=105 cmd=236
		makeSkillItem("\x83\x8F\x83\x43\x83\x76\x83\x82\x83\x43\x83\x58\x83\x60\x83\x83\x81\x5B", 0, false, 0, 10, true ), // id=110 cmd=236
		makeSkillItem("\x83\x58\x83\x76\x83\x8A\x83\x93\x83\x4F\x83\x45\x83\x42\x83\x93\x83\x68", 0, true , 1,  2, false), // id=102 cmd=623
		makeSkillItem("\x83\x74\x83\x89\x83\x62\x83\x56\x83\x85\x83\x49\x83\x75\x83\x58\x83\x76\x83\x8A\x83\x93\x83\x4F", 0, false, 1,  7, true ), // id=107 cmd=623
		makeSkillItem("\x83\x58\x83\x5E\x83\x65\x83\x42\x83\x62\x83\x4E\x83\x4F\x83\x8A\x81\x5B\x83\x93", 0, false, 1, 12, true ), // id=112 cmd=623
		makeSkillItem("\x83\x49\x81\x5B\x83\x5E\x83\x80\x83\x47\x83\x62\x83\x57", 0, true , 2,  3, false), // id=103 cmd=214
		makeSkillItem("\x83\x49\x81\x5B\x83\x5E\x83\x80\x83\x75\x83\x8C\x81\x5B\x83\x68", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x83\x74\x83\x48\x81\x5B\x83\x8B\x83\x58\x83\x89\x83\x62\x83\x56\x83\x83\x81\x5B", 0, false, 2, 13, true ), // id=113 cmd=214
		makeSkillItem("\x83\x68\x83\x88\x81\x5B\x83\x58\x83\x73\x83\x41", 0, true , 3,  4, false), // id=104 cmd=421
		makeSkillItem("\x83\x47\x83\x81\x83\x89\x83\x8B\x83\x68\x83\x56\x83\x65\x83\x42", 0, false, 3,  9, true ), // id=109 cmd=421
		makeSkillItem("\x83\x5F\x83\x43\x83\x41\x83\x82\x83\x93\x83\x68\x83\x6E\x81\x5B\x83\x68\x83\x6C\x83\x58", 0, false, 3, 14, true ), // id=114 cmd=421
		makeSkillItem("\x83\x45\x83\x42\x83\x93\x83\x5E\x81\x5B\x83\x47\x83\x8C\x83\x81\x83\x93\x83\x67", 0, true , 4,  1, false), // id=101 cmd=22
		makeSkillItem("\x83\x52\x83\x93\x83\x66\x83\x93\x83\x58\x83\x68\x83\x6F\x83\x75\x83\x8B", 0, false, 4,  6, true ), // id=106 cmd=22
		makeSkillItem("\x83\x58\x83\x65\x83\x42\x83\x62\x83\x4C\x81\x5B\x83\x6F\x83\x75\x83\x8B", 0, false, 4, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeOptionsItem(kInfPhiloStoneShiftJIS, kOnOffOptionsShiftJIS,        2, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_youmu = {
	17,
	{{
		makeSkillItem("\x94\xBD\x8E\xCB\x89\xBA\x8A\x45\x8E\x61", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x8C\x8B\xE6\xE6\xE6\xE5\x8E\x61", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x97\xD3\x8B\x43\x8E\x61", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x8C\xB7\x8C\x8E\x8E\x61", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x90\xDC\x95\x9A\x96\xB3\x8A\xD4", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\xE0\x76\x8A\xE1\x8C\x95", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x90\xB6\x8E\x80\x97\xAC\x93\x5D\x8E\x61", 0, true , 2,  2, false), // id=102 cmd=214
		makeSkillItem("\x90\x53\x8F\xB4\x8E\x61", 0, false, 2,  6, true ), // id=106 cmd=214
		makeSkillItem("\x93\xAA\x8F\xE3\x89\xD4\x99\x92\x8E\x61", 0, false, 2, 10, true ), // id=110 cmd=214
		makeSkillItem("\x9C\xDF\x8D\xBF\x82\xCC\x94\x9B", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x88\xAB\x82\xB5\x8D\xB0", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x8A\xEF\x82\xD1\x94\xBC\x90\x67", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeOptionsItem(kInfTeketenShiftJIS,   kOnOffOptionsShiftJIS,         2, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_remilia = {
	16,
	{{
		makeSkillItem("\x83\x66\x81\x5B\x83\x82\x83\x93\x83\x8D\x81\x5B\x83\x68\x83\x45\x83\x48\x81\x5B\x83\x4E", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x83\x94\x83\x40\x83\x93\x83\x70\x83\x43\x83\x41\x83\x4E\x83\x8D\x83\x45", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x83\x67\x83\x8A\x83\x62\x83\x4E\x83\x58\x83\x5E\x81\x5B\x83\x66\x83\x72\x83\x8B", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x83\x66\x81\x5B\x83\x82\x83\x93\x83\x8D\x81\x5B\x83\x68\x83\x4E\x83\x8C\x83\x43\x83\x68\x83\x8B", 0, true , 1,  2, false), // id=102 cmd=623
		makeSkillItem("\x83\x8D\x83\x50\x83\x62\x83\x67\x83\x4C\x83\x62\x83\x4E\x83\x41\x83\x62\x83\x76", 0, false, 1,  6, true ), // id=106 cmd=623
		makeSkillItem("\x83\x6F\x83\x93\x83\x70\x83\x43\x83\x41\x83\x4C\x83\x58", 0, false, 1, 10, true ), // id=110 cmd=623
		makeSkillItem("\x83\x54\x81\x5B\x83\x94\x83\x40\x83\x93\x83\x67\x83\x74\x83\x89\x83\x43\x83\x84\x81\x5B", 0, true , 2,  1, false), // id=101 cmd=214
		makeSkillItem("\x83\x60\x83\x46\x81\x5B\x83\x93\x83\x4D\x83\x83\x83\x93\x83\x4F", 0, false, 2,  5, true ), // id=105 cmd=214
		makeSkillItem("\x83\x66\x83\x82\x83\x93\x83\x59\x83\x66\x83\x42\x83\x69\x81\x5B\x83\x74\x83\x48\x81\x5B\x83\x4E", 0, false, 2,  9, true ), // id=109 cmd=214
		makeSkillItem("\x83\x66\x81\x5B\x83\x82\x83\x93\x83\x8D\x81\x5B\x83\x68\x83\x41\x83\x8D\x81\x5B", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x83\x56\x81\x5B\x83\x8A\x83\x93\x83\x4F\x83\x74\x83\x42\x83\x41", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x83\x58\x83\x65\x83\x42\x83\x4F\x83\x7D\x83\x69\x83\x43\x83\x55\x81\x5B", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_yuyuko = {
	17,
	{{
		makeSkillItem("\x96\xA2\x90\xB6\x82\xCC\x8C\xF5", 0, true , 0,  1, false), // id=101 cmd=236
		makeSkillItem("\x96\x50\x92\xB1\x96\xE4\x82\xCC\x91\x84", 0, false, 0,  5, true ), // id=105 cmd=236
		makeSkillItem("\x8E\x80\x8A\xD2\x82\xCC\x91\xE5\x92\x6E", 0, false, 0,  9, true ), // id=109 cmd=236
		makeSkillItem("\x8C\xD3\x92\xB1\x96\xB2\x82\xCC\x95\x91", 0, true , 1,  3, false), // id=103 cmd=623
		makeSkillItem("\x8B\x74\x82\xB3\x9B\xA0\x95\x97", 0, false, 1,  7, true ), // id=107 cmd=623
		makeSkillItem("\x83\x5A\x83\x93\x83\x58\x83\x49\x83\x75\x83\x47\x83\x8C\x83\x4B\x83\x93\x83\x58", 0, false, 1, 11, true ), // id=111 cmd=623
		makeSkillItem("\x97\x48\x8C\xD3\x92\xB1", 0, true , 2,  0, false), // id=100 cmd=214
		makeSkillItem("\x8D\x44\x8E\x80\x82\xCC\x97\xEC", 0, false, 2,  4, true ), // id=104 cmd=214
		makeSkillItem("\x83\x58\x83\x74\x83\x42\x83\x41\x83\x75\x83\x8B\x81\x5B\x83\x80", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x8E\xBB\x8A\x46\x9C\x66\x9C\x72", 0, true , 3,  2, false), // id=102 cmd=421
		makeSkillItem("\x97\x55\x97\xEC\x82\xCC\x8A\xC3\x96\xA8", 0, false, 3,  6, true ), // id=106 cmd=421
		makeSkillItem("\x8C\xCC\x90\x6C\x82\xCC\x82\xA8\x93\xCD\x82\xAF\x95\xA8", 0, false, 3, 10, true ), // id=110 cmd=421
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeNumericItem(kResButterflyLvShiftJIS, 0, 4, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_yukari = {
	17,
	{{
		makeSkillItem("\x8A\x4A\x82\xAF\x82\xC4\x89\xF7\x82\xB5\x82\xAB\x8B\xCA\x8E\xE8\x94\xA0", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x8E\x8A\x82\xE9\x8F\x88\x82\xC9\x90\xC2\x8E\x52\x82\xA0\x82\xE8", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x96\xA3\x98\x66\x82\xCC\x83\x47\x83\x54", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x91\x54\x8E\x9B\x82\xC9\x90\xF6\x82\xDE\x97\x64\x92\xB1", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x8C\xB6\x91\x7A\x99\xC2\x8E\x50", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x92\x6D\x94\x5C\x82\xC6\x8B\x72\x82\xCC\x8B\xAB\x8A\x45", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x96\x8D\x90\xCE\x9F\xF9\x97\xAC", 0, true , 2,  2, false), // id=102 cmd=214
		makeSkillItem("\x95\xA8\x8E\xBF\x82\xC6\x94\xBD\x95\xA8\x8E\xBF\x82\xCC\x89\x46\x92\x88", 0, false, 2,  6, true ), // id=106 cmd=214
		makeSkillItem("\x95\xCF\x97\x65\x82\xF0\x8C\xA9\x82\xE9\x8A\xE1", 0, false, 2, 10, true ), // id=110 cmd=214
		makeSkillItem("\x8C\xB6\x91\x7A\x8B\xB6\x91\x7A\x8C\x8A", 0, true , 3,  3, false), // id=103 cmd=421
		makeSkillItem("\x93\xF7\x91\xCC\x95\xAA\x89\xF0\x8B\x40", 0, false, 3,  7, true ), // id=107 cmd=421
		makeSkillItem("\x83\x4C\x83\x7D\x83\x43\x83\x89\x82\xCC\x97\x83", 0, false, 3, 11, true ), // id=111 cmd=421
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeNumericItem(kYukariPillowShiftJIS, 0, 13, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_suika = {
	17,
	{{
		makeSkillItem("\x97\x64\x8B\x53\x2D\x96\xA7\x2D", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x8C\xB3\x8B\x53\x8B\xCA", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x93\xA5\xE8\xE4", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x92\x6E\x97\xEC\x2D\x96\xA7\x2D", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x92\x6E\x97\xEC\x2D\x91\x61\x2D", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x89\xCE\x8B\x53", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x97\x64\x8B\x53\x2D\x91\x61\x2D", 0, true , 2,  2, false), // id=102 cmd=214
		makeSkillItem("\x89\x7D\x96\xB6", 0, false, 2,  6, true ), // id=106 cmd=214
		makeSkillItem("\x8B\x53\x90\x5F\x97\xD3\x89\xCE\x8F\x70", 0, false, 2, 10, true ), // id=110 cmd=214
		makeSkillItem("\xE4\xC2\x8B\x53", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x91\x61\x8B\x53", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x9D\xBA\x8B\x53", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeOptionsItem(kInfMppShiftJIS,       kOnOffOptionsShiftJIS,         2, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_udonge = {
	17,
	{{
		makeSkillItem("\x83\x7D\x83\x43\x83\x93\x83\x68\x83\x47\x83\x4E\x83\x58\x83\x76\x83\x8D\x81\x5B\x83\x57\x83\x87\x83\x93", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x83\x7D\x83\x43\x83\x93\x83\x68\x83\x78\x83\x93\x83\x66\x83\x42\x83\x93\x83\x4F", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x83\x7D\x83\x43\x83\x93\x83\x68\x83\x68\x83\x8D\x83\x62\x83\x73\x83\x93\x83\x4F", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x83\x74\x83\x42\x81\x5B\x83\x8B\x83\x68\x83\x45\x83\x8B\x83\x67\x83\x89\x83\x8C\x83\x62\x83\x68", 0, true , 1,  2, false), // id=102 cmd=623
		makeSkillItem("\x83\x74\x83\x42\x81\x5B\x83\x8B\x83\x68\x83\x45\x83\x8B\x83\x67\x83\x89\x83\x6F\x83\x43\x83\x49\x83\x8C\x83\x62\x83\x67", 0, false, 1,  6, true ), // id=106 cmd=623
		makeSkillItem("\x83\x41\x83\x93\x83\x5F\x81\x5B\x83\x5A\x83\x93\x83\x58\x83\x75\x83\x8C\x83\x43\x83\x4E", 0, false, 1, 10, true ), // id=110 cmd=623
		makeSkillItem("\x83\x43\x83\x8A\x83\x85\x81\x5B\x83\x57\x83\x87\x83\x69\x83\x8A\x83\x42\x83\x75\x83\x89\x83\x58\x83\x67", 0, true , 2,  1, false), // id=101 cmd=214
		makeSkillItem("\x83\x41\x83\x43\x83\x54\x83\x43\x83\x67\x83\x4E\x83\x8A\x81\x5B\x83\x6A\x83\x93\x83\x4F", 0, false, 2,  5, true ), // id=105 cmd=214
		makeSkillItem("\x83\x8A\x83\x62\x83\x76\x83\x8B\x83\x94\x83\x42\x83\x57\x83\x87\x83\x93", 0, false, 2,  9, true ), // id=109 cmd=214
		makeSkillItem("\x83\x66\x83\x42\x83\x58\x83\x72\x83\x8A\x81\x5B\x83\x74\x83\x41\x83\x58\x83\x79\x83\x4E\x83\x67", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\x83\x66\x83\x42\x83\x58\x83\x49\x81\x5B\x83\x5F\x81\x5B\x83\x41\x83\x43", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x83\x41\x83\x4C\x83\x85\x83\x89\x81\x5B\x83\x58\x83\x79\x83\x4E\x83\x67\x83\x8B", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeNumericItem(kReisenElixirShiftJIS, 0, 3, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_aya = {
	16,
	{{
		makeSkillItem("\x8E\xBE\x95\x97\x90\xEE", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x97\xF3\x95\x97\x90\xEE", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x95\x96\x90\xEE\x95\x97", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x8E\xBE\x91\x96\x95\x97\xEA\x72", 0, true , 1,  1, false), // id=101 cmd=214
		makeSkillItem("\x8E\xBE\x91\x96\x97\x44\x94\xFC", 0, false, 1,  5, true ), // id=105 cmd=214
		makeSkillItem("\x93\x56\x8B\xE7\x83\x69\x83\x81\x83\x56", 0, false, 1,  9, true ), // id=109 cmd=214
		makeSkillItem("\x88\xC3\x96\xE9\x82\xCC\xE2\x49", 0, true , 2,  3, false), // id=103 cmd=421
		makeSkillItem("\x8A\x99\x95\x97\x83\x78\x81\x5B\x83\x8A\x83\x93\x83\x4F", 0, false, 2,  7, true ), // id=107 cmd=421
		makeSkillItem("\x93\x56\x8B\xE7\xE2\x49", 0, false, 2, 11, true ), // id=111 cmd=421
		makeSkillItem("\x93\x56\x8B\xE7\x82\xCC\x97\xA7\x95\x97\x98\x49", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x93\x56\x8B\xE7\x82\xCC\x83\x5F\x83\x45\x83\x93\x83\x6F\x81\x5B\x83\x58\x83\x67", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x93\x56\x8B\xE7\x82\xCC\x91\xBE\x8C\xDB", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_komachi = {
	16,
	{{
		makeSkillItem("\x96\xC0\x82\xED\x82\xB8\x90\xB6\x82\xAB\x82\xBD\x90\x6C\x97\xEC", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x8E\x80\x90\x5F\x82\xCC\x91\xE5\x8A\x99", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x92\xCA\x82\xE8\x82\xB7\x82\xAA\x82\xE8\x82\xCC\x90\x6C\x97\xEC", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x95\x82\x82\xA9\x82\xCE\x82\xEA\x82\xC8\x82\xA2\x92\x6E\x94\x9B\x97\xEC", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x8E\x80\x8F\x6F\x82\xCC\x95\x97", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x8E\x4F\x93\x72\x82\xCC\x8F\x4D", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x91\xD3\x91\xC4\x82\xC9\x90\xB6\x82\xAB\x82\xBD\x95\x82\x97\x56\x97\xEC", 0, true , 2,  3, false), // id=103 cmd=214
		makeSkillItem("\x8E\xE2\x82\xB5\x82\xAA\x82\xE8\x89\xAE\x82\xCC\x8B\xD9\x94\x9B\x97\xEC", 0, false, 2,  7, true ), // id=107 cmd=214
		makeSkillItem("\x97\xA3\x8D\xB0\x82\xCC\x8A\x99", 0, false, 2, 11, true ), // id=111 cmd=214
		makeSkillItem("\x92\x45\x8D\xB0\x82\xCC\x8B\x56", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x96\xB3\x8A\xD4\x82\xCC\x93\xB9", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x82\xA8\x8C\x7D\x82\xA6\x91\xCC\x8C\xB1\x94\xC5", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_iku = {
	16,
	{{
		makeSkillItem("\x97\xB4\x8B\x9B\x82\xCC\x88\xEA\x8C\x82", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x97\xB4\x90\x5F\x82\xCC\x88\xEA\x8C\x82", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x90\x85\x93\xBE\x82\xCC\x97\xB4\x8B\x9B", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x89\x48\x88\xDF\x82\xCD\x90\x85\x82\xCC\x94\x40\x82\xAD", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x89\x48\x88\xDF\x82\xCD\x95\x97\x82\xCC\x94\x40\x82\xAD", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x93\x56\x8F\x97\x82\xCC\x88\xEA\x8C\x82", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x90\xC3\x93\x64\x97\x55\x93\xB1\x92\x65", 0, true , 2,  3, false), // id=103 cmd=214
		makeSkillItem("\x97\xB4\x90\x5F\x82\xCC\x88\xEE\x8C\xF5\x82\xE8", 0, false, 2,  7, true ), // id=107 cmd=214
		makeSkillItem("\x97\xB4\x82\xCC\x8A\xE1", 0, false, 2, 11, true ), // id=111 cmd=214
		makeSkillItem("\x97\xB4\x8B\x9B\x82\xCC\x93\x7B\x82\xE8", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x97\xB4\x90\x5F\x82\xCC\x93\x7B\x82\xE8", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x97\xB4\x90\x5F\x82\xCC\x95\x45", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_tenshi = {
	16,
	{{
		makeSkillItem("\x94\xF1\x91\x7A\x82\xCC\x88\xD0\x8C\xF5", 0, true , 0,  2, false), // id=102 cmd=236
		makeSkillItem("\x93\x56\x92\x6E\x83\x76\x83\x8C\x83\x58", 0, false, 0,  6, true ), // id=106 cmd=236
		makeSkillItem("\x94\xEA\x91\x7A\x82\xCC\x8C\x95\x8B\x43", 0, false, 0, 10, true ), // id=110 cmd=236
		makeSkillItem("\x94\xF1\x91\x7A\x82\xCC\x8C\x95", 0, true , 1,  3, false), // id=103 cmd=623
		makeSkillItem("\x94\xEA\x91\x7A\x82\xCC\x8C\x95", 0, false, 1,  7, true ), // id=107 cmd=623
		makeSkillItem("\x8F\xB8\x93\x56\x93\xCB", 0, false, 1, 11, true ), // id=111 cmd=623
		makeSkillItem("\x8D\xA3\x8B\x56\x82\xCC\x8C\x95", 0, true , 2,  0, false), // id=100 cmd=214
		makeSkillItem("\x98\x5A\x90\x6B\x2D\x91\x8A\x2D", 0, false, 2,  4, true ), // id=104 cmd=214
		makeSkillItem("\x88\xF6\x89\xCA\x82\xCC\x8C\x95", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x93\x56\x94\xB1\x82\xCC\x90\xCE\x92\x8C", 0, true , 3,  1, false), // id=101 cmd=22
		makeSkillItem("\x8E\xE7\x82\xE8\x82\xCC\x97\x76", 0, false, 3,  5, true ), // id=105 cmd=22
		makeSkillItem("\x92\x6E\x90\xB8\x82\xCC\x8B\x4E\x8F\xB0", 0, false, 3,  9, true ), // id=109 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_sanae = {
	18,
	{{
		makeSkillItem("\x95\x97\x8B\x4E\x82\xB1\x82\xB5", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x94\x67\x8B\x4E\x82\xB1\x82\xB5", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x90\xAF\x97\x8E\x82\xC6\x82\xB5", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x8A\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\x93\xCB", 0, true , 1,  2, false), // id=102 cmd=623
		makeSkillItem("\x8A\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\x95\x97", 0, false, 1,  6, true ), // id=106 cmd=623
		makeSkillItem("\x8A\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\x8C\xE4\x92\x8C", 0, false, 1, 10, true ), // id=110 cmd=623
		makeSkillItem("\x8D\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\x8F\x82", 0, true , 2,  3, false), // id=103 cmd=214
		makeSkillItem("\x8D\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\x93\x53\x97\xD6", 0, false, 2,  7, true ), // id=107 cmd=214
		makeSkillItem("\x8D\xA3\x90\x5F\x8F\xB5\x97\x88\x81\x40\xE3\xA9", 0, false, 2, 11, true ), // id=111 cmd=214
		makeSkillItem("\x82\xA8\x82\xDD\x82\xAD\x82\xB6\x94\x9A\x92\x65", 0, true , 3,  1, false), // id=101 cmd=22
		makeSkillItem("\x83\x58\x83\x4A\x83\x43\x83\x54\x81\x5B\x83\x79\x83\x93\x83\x67", 0, false, 3,  5, true ), // id=105 cmd=22
		makeSkillItem("\x83\x52\x83\x6F\x83\x8B\x83\x67\x83\x58\x83\x76\x83\x8C\x83\x62\x83\x68", 0, false, 3,  9, true ), // id=109 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
		makeOptionsItem(kOmikujiShiftJIS,      kOmikujiOptionsShiftJIS,       5, 0),
		makeOptionsItem(kSanaeMaxGaugeShiftJIS, kSanaeMaxGaugeOptionsShiftJIS, 4, 0),
	}}
};

constexpr MenuPageSpec kCharSpec_chirno = {
	16,
	{{
		makeSkillItem("\x83\x41\x83\x43\x83\x56\x83\x4E\x83\x8B\x83\x56\x83\x85\x81\x5B\x83\x67", 0, true , 0,  0, false), // id=100 cmd=236
		makeSkillItem("\x83\x74\x83\x8D\x83\x58\x83\x67\x83\x73\x83\x89\x81\x5B\x83\x59", 0, false, 0,  4, true ), // id=104 cmd=236
		makeSkillItem("\x97\xE2\x93\x80\x8C\xF5\x90\xFC", 0, false, 0,  8, true ), // id=108 cmd=236
		makeSkillItem("\x83\x74\x83\x8A\x81\x5B\x83\x59\x83\x5E\x83\x62\x83\x60\x83\x7E\x81\x5B", 0, true , 1,  3, false), // id=103 cmd=623
		makeSkillItem("\x83\x41\x83\x43\x83\x56\x83\x4E\x83\x8B\x83\x89\x83\x43\x83\x59", 0, false, 1,  7, true ), // id=107 cmd=623
		makeSkillItem("\x83\x41\x83\x43\x83\x56\x83\x4E\x83\x8B\x83\x5C\x81\x5B\x83\x68", 0, false, 1, 11, true ), // id=111 cmd=623
		makeSkillItem("\x90\x5E\x89\xC4\x82\xCC\x83\x58\x83\x6D\x81\x5B\x83\x7D\x83\x93", 0, true , 2,  1, false), // id=101 cmd=214
		makeSkillItem("\x83\x41\x83\x43\x83\x58\x83\x60\x83\x83\x81\x5B\x83\x57", 0, false, 2,  5, true ), // id=105 cmd=214
		makeSkillItem("\x83\x41\x83\x43\x83\x58\x83\x4C\x83\x62\x83\x4E", 0, false, 2,  9, true ), // id=109 cmd=214
		makeSkillItem("\x83\x8A\x83\x67\x83\x8B\x83\x41\x83\x43\x83\x58\x83\x6F\x81\x5B\x83\x4F", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x83\x41\x83\x43\x83\x56\x83\x4E\x83\x8B\x83\x7B\x83\x80", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x83\x74\x83\x8D\x81\x5B\x83\x59\x83\x93\x97\xE2\x93\x80\x96\x40", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_meirin = {
	16,
	{{
		makeSkillItem("\x96\x46\x94\x67", 0, true , 0,  3, false), // id=103 cmd=236
		makeSkillItem("\x90\x85\x8C\x60\x91\xBE\x8B\xC9\x8C\x9D", 0, false, 0,  7, true ), // id=107 cmd=236
		makeSkillItem("\x8D\xCA\x89\x4A", 0, false, 0, 11, true ), // id=111 cmd=236
		makeSkillItem("\x8D\x67\x96\x43", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x8D\x67\x90\xA1\x99\x8D", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x8C\xD5\x99\xA4", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x97\x86\x8C\xF5\x95\xE0", 0, true , 2,  0, false), // id=100 cmd=214
		makeSkillItem("\x97\xF3\x93\xF8\x8C\x9D", 0, false, 2,  4, true ), // id=104 cmd=214
		makeSkillItem("\x8D\x7E\x89\xD8\x8F\x52", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x89\xA9\x90\x6B\x8B\x72", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x92\x6E\x97\xB4\x94\x67", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x93\x56\x97\xB4\x8B\x72", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_utsuho = {
	16,
	{{
		makeSkillItem("\x83\x4F\x83\x89\x83\x45\x83\x93\x83\x68\x83\x81\x83\x8B\x83\x67", 0, true , 0,  1, false), // id=101 cmd=236
		makeSkillItem("\x83\x77\x83\x8B\x83\x51\x83\x43\x83\x55\x81\x5B", 0, false, 0,  5, true ), // id=105 cmd=236
		makeSkillItem("\x83\x8C\x83\x43\x83\x66\x83\x42\x83\x41\x83\x93\x83\x67\x83\x75\x83\x8C\x81\x5B\x83\x68", 0, false, 0,  9, true ), // id=109 cmd=236
		makeSkillItem("\x83\x74\x83\x8C\x83\x41\x83\x41\x83\x62\x83\x76", 0, true , 1,  0, false), // id=100 cmd=623
		makeSkillItem("\x83\x8D\x83\x50\x83\x62\x83\x67\x83\x5F\x83\x43\x83\x75", 0, false, 1,  4, true ), // id=104 cmd=623
		makeSkillItem("\x83\x81\x83\x8B\x83\x65\x83\x42\x83\x93\x83\x4F\x97\x81\x82\xD1\x82\xB9\x8F\x52\x82\xE8", 0, false, 1,  8, true ), // id=108 cmd=623
		makeSkillItem("\x83\x56\x83\x85\x81\x5B\x83\x65\x83\x42\x83\x93\x83\x4F\x83\x58\x83\x5E\x81\x5B", 0, true , 2,  3, false), // id=103 cmd=214
		makeSkillItem("\x83\x8C\x83\x67\x83\x8D\x8C\xB4\x8E\x71\x8A\x6A\x83\x82\x83\x66\x83\x8B", 0, false, 2,  7, true ), // id=107 cmd=214
		makeSkillItem("\x8A\x6A\x94\x4D\x82\xCC\x89\x85\x97\xEC", 0, false, 2, 11, true ), // id=111 cmd=214
		makeSkillItem("\x83\x75\x83\x8C\x83\x43\x83\x4E\x83\x54\x83\x93", 0, true , 3,  2, false), // id=102 cmd=22
		makeSkillItem("\x83\x56\x83\x85\x81\x5B\x83\x65\x83\x42\x83\x93\x83\x4F\x83\x54\x83\x93", 0, false, 3,  6, true ), // id=106 cmd=22
		makeSkillItem("\x92\x6E\x8D\x96\x94\x67\x93\xAE\x96\x43", 0, false, 3, 10, true ), // id=110 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

constexpr MenuPageSpec kCharSpec_suwako = {
	16,
	{{
		makeSkillItem("\x91\xE5\x92\x6E\x82\xCC\x8C\xCE", 0, true , 0,  2, false), // id=102 cmd=236
		makeSkillItem("\x8C\xC3\x91\xE3\xE3\xC5\x90\x89", 0, false, 0,  6, true ), // id=106 cmd=236
		makeSkillItem("\x8A\x5E\x90\xCE\x90\x5F", 0, false, 0, 10, true ), // id=110 cmd=236
		makeSkillItem("\x91\xE5\x89\xDA\xE5\xAF\x90\x5F", 0, true , 1,  1, false), // id=101 cmd=623
		makeSkillItem("\x8C\xC3\x82\xCC\x93\x53\x97\xD6", 0, false, 1,  5, true ), // id=105 cmd=623
		makeSkillItem("\x8E\xE8\x92\xB7\x91\xAB\x92\xB7\x82\xB3\x82\xF1", 0, false, 1,  9, true ), // id=109 cmd=623
		makeSkillItem("\x8C\xC3\x82\xCC\x8A\xD4\x8C\x87\x90\xF2", 0, true , 2,  0, false), // id=100 cmd=214
		makeSkillItem("\x90\x85\x8A\x5E\x90\x5F", 0, false, 2,  4, true ), // id=104 cmd=214
		makeSkillItem("\x89\x4A\x82\xF0\x8C\xC4\x82\xD4\x89\x4A\x8A\x5E", 0, false, 2,  8, true ), // id=108 cmd=214
		makeSkillItem("\x93\x79\x92\x85\x90\x5F\x82\xCC\xE2\x4D\x82\xE8", 0, true , 3,  3, false), // id=103 cmd=22
		makeSkillItem("\xE2\x4D\x82\xE7\x82\xEA\x82\xBD\x91\xE5\x92\x6E", 0, false, 3,  7, true ), // id=107 cmd=22
		makeSkillItem("\x83\x7E\x83\x56\x83\x83\x83\x4F\x83\x57\x82\xB3\x82\xDC\x82\xCC\xE2\x4D\x82\xE8", 0, false, 3, 11, true ), // id=111 cmd=22
		makeBuffItem(kControlRodShiftJIS,      CharBuffKind::ControlRod,      4),
		makeBuffItem(kSacrificialDollShiftJIS, CharBuffKind::SacrificialDoll, 4),
		makeBuffItem(kTenguFanShiftJIS,        CharBuffKind::TenguFan,        4),
		makeBuffItem(kThreeDropsShiftJIS,      CharBuffKind::ThreeDrops,      4),
	}}
};

const MenuPageSpec &getCharPageSpec(SokuLib::Character chrId)
{
	switch (chrId) {
	case SokuLib::CHARACTER_REIMU: return kCharSpec_reimu;
	case SokuLib::CHARACTER_MARISA: return kCharSpec_marisa;
	case SokuLib::CHARACTER_SAKUYA: return kCharSpec_sakuya;
	case SokuLib::CHARACTER_ALICE: return kCharSpec_alice;
	case SokuLib::CHARACTER_PATCHOULI: return kCharSpec_patchouli;
	case SokuLib::CHARACTER_YOUMU: return kCharSpec_youmu;
	case SokuLib::CHARACTER_REMILIA: return kCharSpec_remilia;
	case SokuLib::CHARACTER_YUYUKO: return kCharSpec_yuyuko;
	case SokuLib::CHARACTER_YUKARI: return kCharSpec_yukari;
	case SokuLib::CHARACTER_SUIKA: return kCharSpec_suika;
	case SokuLib::CHARACTER_REISEN: return kCharSpec_udonge;
	case SokuLib::CHARACTER_AYA: return kCharSpec_aya;
	case SokuLib::CHARACTER_KOMACHI: return kCharSpec_komachi;
	case SokuLib::CHARACTER_IKU: return kCharSpec_iku;
	case SokuLib::CHARACTER_TENSHI: return kCharSpec_tenshi;
	case SokuLib::CHARACTER_SANAE: return kCharSpec_sanae;
	case SokuLib::CHARACTER_CIRNO: return kCharSpec_chirno;
	case SokuLib::CHARACTER_MEILING: return kCharSpec_meirin;
	case SokuLib::CHARACTER_UTSUHO: return kCharSpec_utsuho;
	case SokuLib::CHARACTER_SUWAKO: return kCharSpec_suwako;
	default: return kDefaultCharPageSpec;
	}
}
