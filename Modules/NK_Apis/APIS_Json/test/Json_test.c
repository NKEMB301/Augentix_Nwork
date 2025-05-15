#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>

#include "NK_Export.h"

#define JSON_FILE_READ "./json-patch-tests/tests.json"
#define JSON_FILE_SAVE "./tests.json"


#if 0
struct record
{
    const char *precision;
    double lat;
    double lon;
    const char *address;
    const char *city;
    const char *state;
    const char *zip;
    const char *country;
};


int test1(void* lparam, int* aa, int a)
{
	printf("%d,%d,%d \n", *(int*)lparam, *aa, a);
	return 0;
}


static void create_objects(void)
{
    /* declare a few. */
    NK_HOBJECT *root = NULL;
    NK_HOBJECT *fmt = NULL;
    NK_HOBJECT *img = NULL;
    NK_HOBJECT *thm = NULL;
    NK_HOBJECT *fld = NULL;
    NK_Int i = 0;

    /* Our "days of the week" array: */
    const char *strings[7] =
    {
        "Sunday",
        "Monday",
        "Tuesday",
        "Wednesday",
        "Thursday",
        "Friday",
        "Saturday"
    };
    /* Our matrix: */
    int numbers[3][3] =
    {
        {0, -1, 0},
        {1, 0, 0},
        {0 ,0, 1}
    };
    /* Our "gallery" item: */
    int ids[4] = { 116, 943, 234, 38793 };
    /* Our array of "records": */
    struct record fields[2] =
    {
        {
            "zip",
            37.7668,
            -1.223959e+2,
            "",
            "SAN FRANCISCO",
            "CA",
            "94107",
            "US"
        },
        {
            "zip",
            37.371991,
            -1.22026e+2,
            "",
            "SUNNYVALE",
            "CA",
            "94085",
            "US"
        }
    };
    volatile double zero = 0.0;

    /* Here we construct some JSON standards, from the JSON site. */

    /* Our "Video" datatype: */
    root = JSON_CreateObject();
    JSON_AddStringToObject(root, "name", "Jack (\"Bee\") Nimble");
    JSON_AddItemToObject(root, "format", fmt = JSON_CreateObject());
    JSON_AddStringToObject(fmt, "type", "rect");
    JSON_AddNumberToObject(fmt, "width", 1920);
    JSON_AddNumberToObject(fmt, "height", 1080);
    JSON_AddBoolToObject (fmt, "bad", NK_TRUE);

    JSON_AddFalseToObject (fmt, "interlace");
    JSON_AddNumberToObject(fmt, "frame rate", 24);

	//JSON_SetIntItem(fmt,"type","12w343e");

	NK_Int a = 2345;
	JSON_SetFloatItem(fmt,"height", 1089);
    /* formatted print */
    char* out = JSON_Print(root);
	printf("\n %s \n" , out);

	NK_Float ba = 0;

	JSON_GetFloatItem(fmt,"height", &ba);
	printf("%0.2f \n" , ba);


	NK_Int nbool = 0;
	JSON_GetBoolItem(fmt,"bad", &nbool);

	NK_Char pstr[128] = {0};
	JSON_GetStrItem(root, "name", pstr);
	JSON_GetIntItem(fmt,"width", &a);

	printf("%0.2f nbool=%d, %s,a=%d\n" , ba, nbool, pstr,a);


    JSON_Delete(root);

    /* Our "days of the week" array: */
    root = APIS_JSON_CreateStringArray(strings, 7);

	out = JSON_Print(root);
	printf("\n %s \n" , out);
    JSON_Delete(root);

#if 1

    /* Our matrix: */
    root = JSON_CreateArray();
    for (i = 0; i < 3; i++)
    {
        JSON_AddItemToArray(root, cJSON_CreateIntArray(numbers[i], 3));
    }

    /* cJSON_ReplaceItemInArray(root, 1, cJSON_CreateString("Replacement")); */

	out = JSON_Print(root);
	printf("\n %s \n" , out);

    JSON_Delete(root);

    /* Our "gallery" item: */
    root = JSON_CreateObject();
    JSON_AddItemToObject(root, "Image", img = cJSON_CreateObject());
    JSON_AddNumberToObject(img, "Width", 800);
    JSON_AddNumberToObject(img, "Height", 600);
    JSON_AddStringToObject(img, "Title", "View from 15th Floor");
    JSON_AddItemToObject(img, "Thumbnail", thm = cJSON_CreateObject());
    JSON_AddStringToObject(thm, "Url", "http:/*www.example.com/image/481989943");
    JSON_AddNumberToObject(thm, "Height", 125);
    JSON_AddStringToObject(thm, "Width", "100");
    JSON_AddItemToObject(img, "IDs", cJSON_CreateIntArray(ids, 4));

	out = JSON_Print(root);
	printf("\n %s \n" , out);

    JSON_Delete(root);

    /* Our array of "records": */
    root = JSON_CreateArray();
    for (i = 0; i < 2; i++)
    {
        JSON_AddItemToArray(root, fld = cJSON_CreateObject());
        JSON_AddStringToObject(fld, "precision", fields[i].precision);
        JSON_AddNumberToObject(fld, "Latitude", fields[i].lat);
        JSON_AddNumberToObject(fld, "Longitude", fields[i].lon);
        JSON_AddStringToObject(fld, "Address", fields[i].address);
        JSON_AddStringToObject(fld, "City", fields[i].city);
        JSON_AddStringToObject(fld, "State", fields[i].state);
        JSON_AddStringToObject(fld, "Zip", fields[i].zip);
        JSON_AddStringToObject(fld, "Country", fields[i].country);
    }

    /* cJSON_ReplaceItemInObject(cJSON_GetArrayItem(root, 1), "City", cJSON_CreateIntArray(ids, 4)); */

	out = JSON_Print(root);
	printf("\n %s \n" , out);

    JSON_Delete(root);

    root = JSON_CreateObject();
    JSON_AddNumberToObject(root, "number", 0);

	out = JSON_Print(root);
	printf("\n %s \n" , out);

    JSON_Delete(root);
#endif

}

int* tla(int ab,int nsize)
{
	int *pa = malloc(sizeof(nsize));
	*pa = ab;
	return pa;
}
#endif

//////////////////////////////////////////////////////////////////////////////////////////////////////////
////registered
typedef struct  tagTDREGISTER_REQ_
{
	char msgType[64];
	char userMobile[64];
	char userToken[64];
	char deviceMacAddress[64];
	char deviceId[64];
	char deviceModelId[64];
	char comment[64];
} stTDREGISTERREQ ,*pstTDREGISTERREQ;

typedef struct  tagTDREGISTER_RESP_
{
	char msgType[64];
	char deviceToken[64];
	char unifiedId[64];
} stTDREGISTERRESP ,*pstTDREGISTERRESP;



char* status2str(int status)
{
	if(0 == status) return "Off";
	if(1 == status) return "On";
	if(2 == status) return "Auto";
	return "";
}
int str2status(char* pStrStatus)
{
	if(0 == strcmp(pStrStatus, "Off")) 	return 0;
	if(0 == strcmp(pStrStatus, "On")) 	return 1;
	if(0 == strcmp(pStrStatus, "Auto")) return 2;
	return -1;
}


int TDREG_MakeJson(pstTDREGISTERREQ ptdRegister, char* pRegisterJson)
{

    NK_HOBJECT* root = JSON_CreateObject();
	if(NULL == root)
	{
		return -1;
	}

	//JSON_AddStringToObject(root, "msgType"		, "MSG_P_THD_ADD_CAMERA_REQ");
    JSON_AddStringToObject(root, "userMobile"	, &ptdRegister->userMobile);

	return 0;

}

#if 0
int TDREG_PareJson(char* pRespJson , pstTDREGISTERRESP pTDResp, int* errorCode)
{
	char strCode[6];
	//char strMsgType[64];
    NK_HOBJECT root = NK_Nil;
    if(NULL == (root = JSON_Parse(pRespJson)))
    {
    	return -1;
    }
#if 0
	JSON_GetStrItem(root,"msgType", pTDResp->msgType);
	JSON_GetStrItem(root,"deviceToken",pTDResp->deviceToken);
	JSON_GetStrItem(root,"unifiedId",pTDResp->unifiedId);
	JSON_GetStrItem(root,"errorCode",strCode);
    JSON_Delete(root);

	*errorCode = atoi(strCode);
	if(0 != strcmp(pTDResp->msgType,"MSG_P_THD_ADD_CAMERA_RSP"))
	{
		return -1;
	}
#endif
	return 0;
}
#endif

int main(int argc,char *argv[])
{
#if 0
	NK_HOBJECT	pRoot = NK_Nil;
	NK_HJSON hJson = APIS_JSON_Open(JSON_FILE_READ,0);
	if(NK_Nil == hJson ||
		NK_Nil == (pRoot= APIS_JSON_GetRoot(hJson)))
	{
		goto ERROR;
	}
	if(NK_FALSE == APIS_JSON_Save(pRoot,JSON_FILE_SAVE))
	{
		goto ERROR;
	}
	APIS_JSON_Close(hJson);
#endif

	stTDREGISTERREQ tdRegister;
	char  RegisterJson[256];

	memset(&tdRegister , 0 , sizeof(tdRegister));
	memset(&RegisterJson , 0 , sizeof(RegisterJson));

    snprintf(tdRegister.msgType, sizeof(tdRegister.msgType), "%s", "MSG_P_THD_ADD_CAMERA_REQ");
    snprintf(tdRegister.userMobile, sizeof(tdRegister.userMobile),	"%s", "18868934737");
    snprintf(tdRegister.userToken, sizeof(tdRegister.userToken), "%s", "XXXX");
    snprintf(tdRegister.deviceMacAddress, sizeof(tdRegister.deviceMacAddress), "%s", "2059a074e0bc");
    snprintf(tdRegister.deviceId, sizeof(tdRegister.deviceId), "%s", "110234567894562");
    snprintf(tdRegister.deviceModelId, sizeof(tdRegister.deviceModelId), "%s", "Zhejian_zj_cnmobile_001");
    snprintf(tdRegister.comment, sizeof(tdRegister.comment), "%s", "'HW':'3RD-X01', 'FEATURE':0");
	TDREG_MakeJson(&tdRegister, RegisterJson);
	printf("%s \n",RegisterJson);

#if 0
	char* pRespJson = "{ \
    \"errorCode\": \"100\", \
    \"description\": \"\", \
    \"msgType\": \"MSG_P_THD_ADD_CAMERA_RSP\", \
    \"deviceToken\": \"89Q832IF09JISDOFCJIOAWIOJ\", \
    \"unifiedId\": \"KKOWAJFIWI32904493\" \
}";

	stTDREGISTERRESP TDResp;
	int errorCode = 10;
	memset(&TDResp , 0 , sizeof(TDResp));
	TDREG_PareJson(pRespJson , &TDResp, &errorCode);
	printf("msgtype=%s \n" , TDResp.msgType);
	printf("deviceToken=%s \n" , TDResp.deviceToken);
	printf("unifiedId=%s \n" , TDResp.unifiedId);
	printf("errorCode=%d \n" , errorCode);


	memset(&RegisterJson,0 , sizeof(RegisterJson));
	HEDGW_MakeJson("2059a074e0bc" ,"110234567894562",
					"89Q832IF09JISDOFCJIOAWIOJ", RegisterJson);
	printf("RegisterJson=%s,%s,%s,%s \n" , RegisterJson,status2str(0),status2str(1),status2str(2));
	printf("%s \n",status2str(1));
	printf("%d \n",str2status("Off"));
	printf("%d \n",str2status("On"));
#endif



#if 0
	create_objects();

	int lparm = 10;
	int aa = 100;


	test1(&lparm, tla(123,sizeof(int)), 123);
#endif

	LOG_DEBUG("\n test ok!!\n");

	return 0;
ERROR:

	LOG_DEBUG("\n test error!!\n");
	return 0;
}
