/**
 * @Description  : 
 * @Version      : 1.0
 * @Author
 * @Date         : 2024-05-25 16:10:34
 * @copyright
 **/

#ifndef _FAST_CFG_MAKE_H_
#define _FAST_CFG_MAKE_H_

/**
 * @brief json,json
 * 
 * @param filepath json
 * @return int NK_TRUE, NK_FALSE
 */
int nk_fastcfg_init(char *template_path, char *odm_path);

/**
 * @brief 
 *        nk_fastcfg_init
 * @return int NK_TRUE, NK_FALSE
 */
int nk_fastcfg_make_bin();

/**
 * @brief arc,
 * @param arc_path arc
 * @return int NK_TRUE, NK_FALSE
 */
int nk_fastcfg_parse_arc_bin(char *arc_path);



#endif
