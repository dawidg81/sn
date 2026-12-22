#include "level.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <zlib.h>

#include "nbt.h"
#include "network_utils.h"

int gzip_compress_buffer(const uint8_t* src, size_t src_len, uint8_t** dst, size_t* dst_len) {
    z_stream strm = {0};

    int ret =
        deflateInit2(&strm, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
    if (ret != Z_OK) {
        return ret;
    }

    size_t bound = deflateBound(&strm, (uLong)src_len) + 18;
    uint8_t* out_buf = (uint8_t*)malloc(bound);
    if (!out_buf) {
        deflateEnd(&strm);
        return Z_MEM_ERROR;
    }

    strm.next_in = (Bytef*)src;
    strm.avail_in = (uInt)src_len;
    strm.next_out = out_buf;
    strm.avail_out = (uInt)bound;

    ret = deflate(&strm, Z_FINISH);
    if (ret != Z_STREAM_END) {
        free(out_buf);
        deflateEnd(&strm);
        return (ret == Z_OK) ? Z_BUF_ERROR : ret;
    }

    *dst = out_buf;
    *dst_len = strm.total_out;

    deflateEnd(&strm);
    return Z_OK;
}

pthread_mutex_t level_lock = PTHREAD_MUTEX_INITIALIZER;
struct Level level;

void sendLevel(int socket, struct Level* level) {
    int x = level->sizeX, y = level->sizeY, z = level->sizeZ;
    int totalBlocks = x * y * z;
    uint8_t* levelData = malloc(4 + totalBlocks);

    levelData[0] = (totalBlocks >> 24) & 0xFF;
    levelData[1] = (totalBlocks >> 16) & 0xFF;
    levelData[2] = (totalBlocks >> 8) & 0xFF;
    levelData[3] = totalBlocks & 0xFF;

    pthread_mutex_lock(&level_lock);
    memcpy(levelData + 4, level->blocks, totalBlocks);
    pthread_mutex_unlock(&level_lock);

    uLongf compressedSize = compressBound(4 + totalBlocks) + 18;
    uint8_t* compressed = malloc(compressedSize);

    z_stream zs = {};
    int ret = deflateInit2(&zs, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY);
    if (ret != Z_OK) {
        printf("Deflating failed: %d\n", ret);

        free(levelData);
        free(compressed);

        return;
    }

    zs.next_in = levelData;
    zs.avail_in = (uInt)(4 + totalBlocks);
    zs.next_out = compressed;
    zs.avail_out = (uInt)compressedSize;

    ret = deflate(&zs, Z_FINISH);
    if (ret != Z_STREAM_END) {
        printf("Deflating did not finish: %d\n", ret);
        deflateEnd(&zs);
        free(levelData);
        free(compressed);
        return;
    }
    compressedSize = zs.total_out;
    deflateEnd(&zs);
    /* compressed.resize(compressedSize);
       logger.debug("Compr. size: " + to_string(compressedSize));
       logger.debug("Chunks to send: " + to_string((compressedSize + 1023) / 1024));*/

    uint8_t initPacket = 0x02;
    send(socket, (char*)&initPacket, 1, 0);

    size_t offset = 0;
    size_t totalSize = compressedSize;

    while (offset < totalSize) {
        char chunkPacket[1028] = {};
        size_t chunkLen = (1024 < (totalSize - offset)) ? 1024 : (totalSize - offset);
        uint8_t percent = (uint8_t)((offset + chunkLen) * 100 / totalSize);

        chunkPacket[0] = 0x03;
        chunkPacket[1] = (chunkLen >> 8) & 0xFF;
        chunkPacket[2] = chunkLen & 0xFF;
        memcpy(chunkPacket + 3, compressed + offset, chunkLen);
        chunkPacket[1027] = (char)percent;

        send(socket, chunkPacket, 1028, 0);
        offset += chunkLen;
    }

    uint8_t finalPacket[7];
    /*uint16_t sx = (uint16_t)x;
      uint16_t sy = (uint16_t)y;
      uint16_t sz = (uint16_t)z;*/

    finalPacket[0] = 0x04;
    write_u16_be(finalPacket, 1, x);
    write_u16_be(finalPacket, 3, y);
    write_u16_be(finalPacket, 5, z);
    send(socket, (char*)finalPacket, sizeof(finalPacket), 0);
    free(levelData);
    free(compressed);
}

/*void new_level(int new_socket) {
  level.sizeX = 256;
  level.sizeY = 64;
  level.sizeZ = 256;

  int total = level.sizeX * level.sizeY * level.sizeZ;
  level.blocks = malloc(total);

  for (int i = 0; i < total; i++) {
  level.blocks[i] = 0;
  }

  sendLevel(new_socket, &level);
  }*/

void level_init(void) {
    level.sizeX = 256;
    level.sizeY = 64;
    level.sizeZ = 256;

    size_t total = (size_t)level.sizeX * level.sizeY * level.sizeZ;
    level.blocks = calloc(total, 1);
}

int save_level() {
    /* NBT might be an overkill for
     map data saving format.

    Reverting to old format but
    GZIPpping the data the same way
    it has been done with sending
    level data packet ^^^ */

    /*if(fwrite(level.blocks, (size_t)level.sizeX * level.sizeY * level.sizeZ, 1, file_ptr) == 0){
      printf("ERROR: Failed to write world data to file\n");
      pthread_mutex_unlock(&level_lock);
      fclose(file_ptr); return 1;
      }*/

    /* nbt_tag_t* cw_start = nbt_new_tag_compound(); */
    /* nbt_set_tag_name(cw_start, "ClassicWorld", 12); */

    /* nbt_tag_t* cw_fversion = nbt_new_tag_byte(1); */
    /* nbt_set_tag_name(cw_fversion, "FormatVersion", 13); */
    /* nbt_tag_compound_append(cw_start, cw_fversion); */

    /* nbt_tag_t* cw_name = nbt_new_tag_string("snLevel", 7); */
    /* nbt_set_tag_name(cw_name, "Name", 4); */
    /* nbt_tag_compound_append(cw_start, cw_name); */

    /* nbt_tag_t* cw_uuid = nbt_new_tag_byte_array(0x00, 16); */
    /* nbt_set_tag_name(cw_uuid, "UUID", 4); */
    /* nbt_tag_compound_append(cw_start, cw_uuid); */

    /* nbt_tag_t* cw_sizeX = nbt_new_tag_short(level.sizeX); */
    /* nbt_set_tag_name(cw_sizeX, "X", 1); */
    /* nbt_tag_compound_append(cw_start, cw_sizeX); */

    /* nbt_tag_t* cw_sizeY = nbt_new_tag_short(level.sizeY); */
    /* nbt_set_tag_name(cw_sizeY, "Y", 1); */
    /* nbt_tag_compound_append(cw_start, cw_sizeY); */

    /* nbt_tag_t* cw_sizeZ = nbt_new_tag_short(level.sizeZ); */
    /* nbt_set_tag_name(cw_sizeZ, "Z", 1); */
    /* nbt_tag_compound_append(cw_start, cw_sizeZ); */

    /* nbt_tag_t* cw_origin = nbt_new_tag_compound(); */
    /* nbt_set_tag_name(cw_origin, "CreatedBy", 9); */
    /* nbt_tag_compound_append(cw_start, cw_origin); */

    /* nbt_tag_t* cw_origin_service = nbt_new_tag_string("sn", 2); */
    /* nbt_set_tag_name(cw_origin_service, "Service", 7); */
    /* nbt_tag_compound_append(cw_origin, cw_origin_service); */

    /* nbt_tag_t* cw_origin_author = nbt_new_tag_string("Server", 6); */
    /* nbt_set_tag_name(cw_origin_author, "Username", 8); */
    /* nbt_tag_compound_append(cw_origin, cw_origin_author); */

    /* nbt_tag_t* cw_mapgen = nbt_new_tag_compound(); */
    /* nbt_set_tag_name(cw_mapgen, "MapGenerator", 12); */
    /* nbt_tag_compound_append(cw_start, cw_mapgen); */

    /* nbt_tag_t* cw_mapgen_software = nbt_new_tag_string("sn", 2); */
    /* nbt_set_tag_name(cw_mapgen_software, "Software", 8); */
    /* nbt_tag_compound_append(cw_mapgen, cw_mapgen_software); */

    /* nbt_tag_t* cw_mapgen_name = nbt_new_tag_string("Undefined", 9); */
    /* nbt_set_tag_name(cw_mapgen_name, "MapGeneratorName", 16); */
    /* nbt_tag_compound_append(cw_mapgen, cw_mapgen_name); */

    /* // nbt_tag_t* time_created; */
    /* // nbt_tag_t* last_accessed; */
    /* // nbt_tag_t* last_modified; */

    /* nbt_tag_t* cw_spawn = nbt_new_tag_compound(); */
    /* nbt_set_tag_name(cw_spawn, "Spawn", 5); */
    /* nbt_tag_compound_append(cw_start, cw_spawn); */

    /* nbt_tag_t* cw_spawn_X = nbt_new_tag_short(level.sizeX / 2); */
    /* nbt_set_tag_name(cw_spawn_X, "X", 1); */
    /* nbt_tag_compound_append(cw_spawn, cw_spawn_X); */

    /* nbt_tag_t* cw_spawn_Y = nbt_new_tag_short(level.sizeY); */
    /* nbt_set_tag_name(cw_spawn_Y, "Y", 1); */
    /* nbt_tag_compound_append(cw_spawn, cw_spawn_Y); */

    /* nbt_tag_t* cw_spawn_Z = nbt_new_tag_short(level.sizeZ / 2); */
    /* nbt_set_tag_name(cw_spawn_Z, "Z", 1); */
    /* nbt_tag_compound_append(cw_spawn, cw_spawn_Z); */

    /* nbt_tag_t* cw_spawn_H = nbt_new_tag_byte(0x00); */
    /* nbt_set_tag_name(cw_spawn_H, "H", 1); */
    /* nbt_tag_compound_append(cw_spawn, cw_spawn_H); */

    /* nbt_tag_t* cw_spawn_P = nbt_new_tag_byte(0x00); */
    /* nbt_set_tag_name(cw_spawn_P, "P", 1); */
    /* nbt_tag_compound_append(cw_spawn, cw_spawn_P); */

    /* uint8_t* compressed_blocks = NULL; */
    /* size_t compressed_size = 0; */

    /* if (gzip_compress_buffer((const uint8_t*)level.blocks, sizeof(level.blocks),
     * &compressed_blocks, */
    /* 			   &compressed_size) == Z_OK) { */
    /*   nbt_tag_t* cw_blocks = nbt_new_tag_byte_array((int8_t*)level.blocks, sizeof(level.blocks));
     */
    /*   nbt_set_tag_name(cw_blocks, "BlockArray", 10); */
    /*   nbt_tag_compound_append(cw_blocks, cw_start); */
    /* } */

    /* nbt_tag_t* cw_metadata = nbt_new_tag_compound(); */
    /* nbt_set_tag_name(cw_metadata, "Metadata", 8); */
    /* nbt_tag_compound_append(cw_metadata, cw_start); */

    /* char buffer[4096]; */
    /* nbt_writer_t writer = {fwrite()(&file_ptr, buffer, sizeof(buffer)),  // ??? */
    /* 			 fwrite()}; */
    /* nbt_write(writer, cw_start); */
    /* nbt_write(writer, cw_fversion); */
    /* nbt_write(writer, cw_name); */
    /* nbt_write(writer, cw_uuid); */
    /* nbt_write(writer, cw_sizeX); */
    /* nbt_write(writer, cw_sizeY); */
    /* nbt_write(writer, cw_sizeZ); */
    /* nbt_write(writer, cw_origin); */
    /* nbt_write(writer, cw_origin_service); */
    /* nbt_write(writer, cw_origin_author); */
    /* nbt_write(writer, cw_mapgen); */
    /* nbt_write(writer, cw_mapgen_software); */
    /* nbt_write(writer, cw_mapgen_name); */
    /* // ... */
    /* nbt_write(writer, cw_spawn); */
    /* nbt_write(writer, cw_spawn_X); */
    /* nbt_write(writer, cw_spawn_Y); */
    /* nbt_write(writer, cw_spawn_Z); */
    /* nbt_write(writer, cw_spawn_H); */
    /* nbt_write(writer, cw_spawn_P); */
    /* nbt_write(writer, cw_blocks); */
    /* nbt_write(writer, cw_metadata); */

    FILE* file_ptr;
    file_ptr = fopen("level.lvl", "wb");
    if (file_ptr == NULL) {
        printf("ERROR: Unable to open the file for world save\n");
        return 1;
    }

    pthread_mutex_lock(&level_lock);

    // TODO: GZIP
    int length = level.sizeX * level.sizeY * level.sizeZ;
    char raw_buffer[6 + length] = {0};

    size_t gzipped_length = 0;
    // change gzipped_length
    char gzipped_buffer[gzipped_length] = {0};  // ???

    /* TODO: Special header at the beginning of the file.
       For now only three 16-bit numbers for X, Y, Z size of the map. */
    short header_x = level.sizeX;
    short header_y = level.sizeY;
    short header_z = level.sizeZ;
    /* Whole buffer: Header + gzipped blocks */
    /* concat 0x 0x 0x 0x 0x 0x */

    /* FILE: concat. { header + level.blocks } <- whole thing gzipped
     header is contacenated { header_x + header_y + header_z }

     Header is 6 bytes.*/

    /*
    raw_buffer[0] = write_u16be
    raw_buffer[2] = write_u16be
    raw_buffer[4] = write_u16be
    raw_buffer[6] = copy level.blocks

    gzip raw_buffer to gzipped_buffer
    */

    gzip_compress_buffer(raw_buffer, length, gzipped_buffer, sizeof(gzipped_buffer));

    if (fwrite(level.blocks, sizeof(level.blocks[0]), (size_t)length, file_ptr) == 0) {
        printf("ERROR: Failed to write world data to file\n");
        pthread_mutex_unlock(&level_lock);
        fclose(file_ptr);
        return 1;
    }
    pthread_mutex_unlock(&level_lock);

    fclose(file_ptr);
    return 0;
}

int load_level() {
    /*
      Failure codes:
      1 = file exists but failed to load world data
      -1 = file does not exist. creating a new world
      Successful exit code is 0
    */

    FILE* file;
    file = fopen("level.lvl", "r");
    if (file == NULL) {
        printf("ERROR: Unable to open the file for world load\n");
        return -1;
    }

    fseek(file, 0, SEEK_END);
    int length = ftell(file);
    fseek(file, 0, SEEK_SET);

    pthread_mutex_lock(&level_lock);
    if (fread(level.blocks, (size_t)length, 1, file) == 0) {
        printf("ERROR: Failed to write world data to file\n");
        pthread_mutex_unlock(&level_lock);
        fclose(file);
        return 1;
    }
    pthread_mutex_unlock(&level_lock);

    fclose(file);
    return 0;
}

int level_set_block(struct Level* level, int x, int y, int z, uint8_t id) {
    if (x < 0 || x >= level->sizeX || y < 0 || y >= level->sizeY || z < 0 || z >= level->sizeZ) {
        printf("Tried to modify level out of bounds (%d, %d, %d)\n", x, y, z);
        return -1;
    }

    int index = y * (level->sizeX * level->sizeZ) + z * level->sizeX + x;

    pthread_mutex_lock(&level_lock);
    level->blocks[index] = id;
    pthread_mutex_unlock(&level_lock);

    return 0;
}

uint8_t getBlock(struct Level* level, int x, int y, int z) {
    if (x < 0 || x >= level->sizeX || y < 0 || y >= level->sizeY || z < 0 || z >= level->sizeZ) {
        printf("Tried to check level block out of bounds (%d, %d, %d)\n", x, y, z);
        return 0;
    }

    int index = y * (level->sizeX * level->sizeZ) + z * level->sizeX + x;
    return level->blocks[index];
}
