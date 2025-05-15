#ifndef NK_V2_IPC_APIS_SYSTOOL_H
#define NK_V2_IPC_APIS_SYSTOOL_H


int APIS_SysTool_Load_Module(char *module_file_path);
int APIS_SysTool_Unload_Module(char *drv_name);
pid_t APIS_SysTool_Find_Pid(char *program_name);
int APIS_SysTool_Exec(const char *command);


#endif //NK_V2_IPC_APIS_SYSTOOL_H
