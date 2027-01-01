/* THIS FILE IS GENERATED, DO NOT EDIT! */

const firmware_crc_block_t firmware_101a_crc32[]={
    { (const char *)0xe0020000,   0x5c3640, 0x72c0f2a3 }, // ROMCODE
    { (const char *)0xe0ff3cc8,    0xe79c8, 0xadbd1821 }, // zico_0, zico_1, zico_2
    { (const char *)0xe115d544,    0x76c08, 0x1bbb527d }, // RAM data, RAM code, TCM code
};

firmware_crc_sub_t firmware_crc_list[]={
    { "GM1.01A", firmware_101a_crc32 },
};

const firmware_crc_desc_t firmware_crc_desc={
    (const char *)0xe043122d, // firmware_ver_ptr
    firmware_crc_list,
    1,  // sub_count
    3,  // block_count
};
