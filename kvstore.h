#include<iostream>
#include<vector>
#include<pthread.h>
#include <unistd.h>
#include<string>
#include<time.h> 
#include<cstdint>
#include<fstream>
#include<cmath>

enum LIST_member {TOP,MIDDLE,DOWN,DELed_TOP,DELed_MIDDLE,DELed_DOWN};
enum WAY {LEFT,ON,RIGHT};

typedef struct LIST_KV 
{
	std::string key;
	std::string value; 
	LIST_member ing;
	uint16_t group_size;
	struct LIST_KV *next_one=NULL;
	struct LIST_KV *next_list=NULL;
	struct LIST_KV* grouper = NULL;
}LIST_kv;

class KVstore{
	public:
			bool Put(const std::string &key,const std::string &value);
			bool Get(const std::string &key,std::string& out);
			bool Del(const std::string &key);
			void print() const;
			void file_reader(const std::string& filename);
			void file_writer(const std::string& filename);
			KVstore();
			~KVstore();
	private:
			LIST_kv* search(LIST_kv* cur, std::string key, enum WAY way);
			int jump(std::string key, LIST_kv** cur);
			LIST_kv* head = nullptr;          // 链表头
			size_t count = 0;
			int change_sum = 0;
			uint16_t group_size = 0;
			time_t last_change_time = 0;

};




