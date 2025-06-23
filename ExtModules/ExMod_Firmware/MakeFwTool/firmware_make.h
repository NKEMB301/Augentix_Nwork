
#ifndef _FIRMWARE_MAKE_H_
#define _FIRMWARE_MAKE_H_

#ifdef __cplusplus
extern "C"{
#endif

int firmware_make_init(const char* info, const char* img_path);
int firmware_make_exit();
int firmware_make_rom(const char* path, const char* ext_name, char* ret_file, size_t ret_file_buf_len);
int firmware_make_encrypted_rom(const char* path, const char* ext_name, char* ret_file, size_t ret_file_buf_len);
int firmware_make_bin(const char* path, const char* ext_name, const char* ext_flag, char* ret_file, size_t ret_file_buf_len);
int firmware_make_bin_ex(const char* path, const char* ext_name, const char* ext_flag, char* ret_file, size_t ret_file_buf_len);

#ifdef __cplusplus
}
#endif

#endif

