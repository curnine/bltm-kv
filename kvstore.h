#include<iostream>
#include<vector>
#include<pthread.h>
#include <unistd.h>
#include<string>
#include<time.h> 
#include<cstdint>
#include<fstream>
#include<cmath>
#include <sys/mman.h>

enum LIST_member {TOP,MIDDLE,DOWN,DELed_TOP,DELed_MIDDLE,DELed_DOWN};
enum WAY {LEFT,ON,RIGHT};

typedef struct LIST_KV 
{
	std::string key;
	std::string value; 
	LIST_member ing;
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
			void reset_list(std::string new_filename);
			bool need_rebuild() const;
			void clear_change();
			void WAL_read(std::string filename);
	private:
			LIST_kv* search(LIST_kv* cur, std::string key, enum WAY way);
			int jump(std::string key, LIST_kv** cur);
			LIST_kv* head = nullptr;          
			size_t count = 0;
			int change_sum = 0;
			uint16_t group_size = 1;
};




