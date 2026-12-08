#include "kvstore.h"

 

bool KVstore::Put(const std::string &key,const std::string &value)
{
	LIST_kv* cur = head;
	cur = KVstore::search(cur, key, LEFT);
	if (cur == nullptr) return false;
	LIST_kv* new_node = new LIST_kv;
	new_node->key = key;
	new_node->value = value;
	new_node->ing = DOWN;
	new_node->grouper = cur->grouper;
	if (cur->next_one == nullptr)
	{
		cur->next_one = new_node;
		new_node->next_one = nullptr;
		count++;
		change_sum++;
		return true;
	}
	LIST_kv* sec = cur->next_one;
	new_node->next_one = sec;
	cur->next_one = new_node;
	count++;
	change_sum++;
	return true;
}
bool KVstore::Get(const std::string& key, std::string &out)
{
	LIST_kv* cur = head;
	cur = KVstore::search(cur, key, ON);
	if (cur == nullptr) return false;
	if (cur->ing == DELed_TOP || cur->ing == DELed_MIDDLE || cur->ing == DELed_DOWN)
	{
		std::cout << "key has been deleted\n";
		return false;
	}
	out = cur->value;
	return true;
}
bool KVstore::Del(const std::string& key)
{
	LIST_kv* cur = head;
	cur = KVstore::search(cur, key, ON);
	if (cur == nullptr) { std::cout << "key not found\n"; return false; }
	if (cur->ing == TOP) {
		cur->ing = DELed_TOP;
		count--;
		change_sum++;
	}
	else if (cur->ing == MIDDLE) {
		cur->ing = DELed_MIDDLE;
		count--;
		change_sum++;
	}
	else if (cur->ing == DOWN)
	{
		cur->ing = DELed_DOWN;
		count--;
		change_sum++;
	}
	else
	{
		std::cout << "key has been deleted\n";
	}
	
	return true;
}
	
int KVstore::jump(std::string key, LIST_kv **cur)
{
	LIST_kv *p = head;          // 从链表头开始走
	LIST_kv *next1;
	while(p!=nullptr)
	{
		if(p->key==key)
		{
			*cur = p;
			return 1;               // 已开户
		}
		if (p->ing == TOP||p->ing == DELed_TOP||p->ing==MIDDLE||p->ing==DELed_MIDDLE)
		{
			next1 = p->next_list;
			if (next1 == NULL) next1 = p->next_one;   // 索引层为空时退化成顺序链
			if (next1 == NULL) { *cur = p; return 0; }
			if (key> next1->key)
			{
				p = next1;
				continue;
			}
			else if (key == next1->key)
			{
				*cur = next1;
				return 1;
			}
			else if (key < next1->key)
			{
				next1 = p->next_one;
				if (next1 == NULL) { *cur = p; return 0; }
				if (key > next1->key)
				{
					p = next1;
					continue;
				}
				else if (key == next1->key)
				{
					*cur = next1;
					return 1;
				}
				else if (key < next1->key)
				{
					*cur = p;
					return 0;
				}
			}
		}
		else if(p->ing == DOWN || p->ing == DELed_DOWN)
		{
			next1 = p->next_one;
			if (next1 == NULL) { *cur = p; return 0; }
			if (key > next1->key)
			{
				p = next1;
				continue;
			}
			else if (key == next1->key)
			{
				*cur = next1;
				return 1;
			}
			else if (key < next1->key)
			{
				*cur = p;
				return 0;
			}
		}
		else
		{
			*cur = p;
			return 0;
		}
	}
	*cur = p;        // p 已经是 nullptr
	return 0;
}	
	
LIST_kv* KVstore::search(LIST_kv* cur,std::string key,enum WAY way)
{
	int c = KVstore::jump(key, &cur);
	if (c == 1)
	{
		if (way == LEFT&&(cur->ing == TOP||cur->ing == MIDDLE||cur->ing == DOWN))
		{
			std::cout << "key has been occupied\n";
			return nullptr;
		}
		return cur;
	}
	else
	{
		if (way == ON)
			return nullptr;
		return cur;
	}
}

void KVstore::print() const
{
	LIST_kv* cur = head->next_one;
	while (cur != nullptr)
	{
		if (cur->ing != DELed_TOP && cur->ing != DELed_MIDDLE && cur->ing != DELed_DOWN)
		{
			std::cout << "Key: " << cur->key << ", Value: " << cur->value << std::endl;
		}
		cur = cur->next_one;
	}
	return;
}

KVstore::KVstore()
{
	LIST_kv* new_node = new LIST_kv;
	new_node->key = "";
	new_node->value = "";
	new_node->ing = DOWN;
	new_node->next_one = nullptr;
	new_node->next_list = nullptr;
	new_node->grouper = nullptr;
	head = new_node;
}

KVstore::~KVstore()
{
	LIST_kv* cur = head;
	while (cur != nullptr)
	{
		LIST_kv* next = cur->next_one;
		delete cur;
		cur = next;
	}
}

void KVstore::file_reader(const std::string& filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return;
	}
	std::string line;
	size_t sum;
	std::getline(infile, line);
	/*
	std::vector<LIST_kv*> nodes;
	std::vector<std::string> valuess;
	*/
	if (line.empty())
	{
		infile.close();
		return;
	}
	sum = std::stoull(line);
	count = 0;
	change_sum = 0;
	LIST_kv* cur = head;
	if (sum > 125)
	{
		int i = 0;
		group_size = static_cast<uint16_t>(std::pow(sum, 1.0 / 3.0));
		std::vector<LIST_kv*> list(static_cast<size_t>(group_size) + 1, nullptr);
		while (std::getline(infile, line))
		{
			count++;
			size_t pos = (count - 1) % (static_cast<size_t>(group_size) * static_cast<size_t>(group_size));
			if (pos == 0)
			{
				i = 0;
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = TOP;
					new_node->next_one = nullptr;
					new_node->next_list = nullptr;
					new_node->grouper = list[0];
					if (list[0]) list[0]->next_list = new_node;   // 第一个 TOP 没有前驱
					list[0] = new_node;
					cur->next_one = new_node;
					cur = cur->next_one;
				}
			}
			else if (pos%static_cast<size_t>(group_size)==1)
			{
				i++;
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = MIDDLE;
					new_node->next_one = nullptr;
					new_node->next_list = nullptr;
					new_node->grouper = list[0];
					if(i!=1) 
						list[i-1]->next_list = new_node;
					list[i] = new_node;
					cur->next_one = new_node;
					cur = cur->next_one;
				}
			}
			else
			{
				size_t delimiter_pos = line.find('=');
				if (delimiter_pos != std::string::npos)
				{
					std::string key = line.substr(0, delimiter_pos);
					std::string value = line.substr(delimiter_pos + 1);
					LIST_kv* new_node = new LIST_kv;
					new_node->key = key;
					new_node->value = value;
					new_node->ing = DOWN;
					new_node->next_one = nullptr;
					new_node->next_list = nullptr;
					new_node->grouper = list[i];
					cur->next_one = new_node;
					cur = cur->next_one;
				}
			}
		}
	}
	else
		while (std::getline(infile, line))
		{
			count++;
			size_t delimiter_pos = line.find('=');
			if (delimiter_pos != std::string::npos)
			{
				std::string key = line.substr(0, delimiter_pos);
				std::string value = line.substr(delimiter_pos + 1);
				LIST_kv* new_node = new LIST_kv;
				new_node->key = key;
				new_node->value = value;
				new_node->ing = DOWN;
				new_node->next_one = nullptr;
				new_node->next_list = nullptr;
				new_node->grouper = nullptr;
				cur->next_one = new_node;
				cur = cur->next_one;
			}
		}
	infile.close();
	return;
}

void KVstore::WAL_read(std::string filename)
{
	std::ifstream infile(filename);
	if (!infile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return;
	}
	std::string line;
	while (std::getline(infile, line))
	{
		if (line.empty()) continue;
		size_t eq = line.find('=');
		if (line.compare(0, 3, "put") == 0 && eq != std::string::npos && eq > 4)
			Put(line.substr(4, eq - 4), line.substr(eq + 1));
		else if (line.compare(0, 3, "del") == 0 && line.size() > 4)
			Del(line.substr(4));
	}
	infile.close();
	std::ofstream ofs(filename);  // 打开即清空
	ofs.close();
	return;
}


bool KVstore::file_writer(const std::string& filename)
{
	std::ofstream outfile(filename);
	if (!outfile.is_open())
	{
		std::cerr << "Failed to open file: " << filename << std::endl;
		return false;
	}
	outfile << count << std::endl;
	LIST_kv* cur = head->next_one;
	while (cur != nullptr)
	{
		if (cur->ing != DELed_TOP && cur->ing != DELed_MIDDLE && cur->ing != DELed_DOWN)
		{
			outfile << cur->key << "=" << cur->value << std::endl;
		}
		cur = cur->next_one;
	}
	outfile.close();
	return static_cast<bool>(outfile);
}


void KVstore::reset_list(std::string new_filename)
{
	LIST_kv* cur = head->next_one;
	std::ofstream outfile(new_filename);
	if (!outfile.is_open())
	{
		std::cerr << "Failed to open file: " << new_filename << std::endl;
		return;
	}
	outfile << count << std::endl;
	while(cur != nullptr)
	{
		LIST_kv* temp = cur;
		cur = cur->next_one;
		if (temp->ing != DELed_TOP && temp->ing != DELed_MIDDLE && temp->ing != DELed_DOWN)
		{
			outfile << temp->key << "=" << temp->value << std::endl;
		}
		delete temp;
	}
	outfile.close();
	head->next_one = nullptr;
	change_sum = 0;
	count = 0;
	group_size = 0;
	return;
}











		/*
		* 
		* if (existing_node->next_list == nullptr)
					{
						existing_node->next_list = new_node;
					}
					else
					{
						LIST_kv* temp = existing_node->next_list;
						existing_node->next_list = new_node;
						new_node->next_one = temp;
					}


					if (existing_node->next_list == nullptr)
					{
						existing_node->next_list = new_node;
					}
					else
					{
						LIST_kv* temp = existing_node->next_list;
						existing_node->next_list = new_node;
						new_node->next_one = temp;
					}


					if (existing_node->next_list == nullptr)
				{
					existing_node->next_list = new_node;
				}
				else
				{
					LIST_kv* temp = existing_node->next_list;
					existing_node->next_list = new_node;
					new_node->next_one = temp;
				}



				if (existing_node->next_list == nullptr)
					{
						existing_node->next_list = new_node;
					}
					else
					{
						LIST_kv* temp = existing_node->next_list;
						existing_node->next_list = new_node;
						new_node->next_one = temp;
					}


					LIST_kv* existing_node = KVstore::search(head, key, LEFT);
					if (existing_node == nullptr)
					{
						nodes.push_back(KVstore::search(head, key, ON));
						valuess.push_back(value);
						continue;
					}

					LIST_kv* existing_node = KVstore::search(head, key, LEFT);
				if (existing_node == nullptr)
				{
					nodes.push_back(KVstore::search(head, key, ON));
					valuess.push_back(value);
					continue;
				}



				LIST_kv* existing_node = KVstore::search(head, key, LEFT);
					if (existing_node == nullptr)
					{
						nodes.push_back(KVstore::search(head, key, ON));
						valuess.push_back(value);
						continue;
					}

					LIST_kv* existing_node = KVstore::search(head, key, LEFT);
					if (existing_node == nullptr)
					{
						nodes.push_back(KVstore::search(head, key, ON));
						valuess.push_back(value);
						continue;
					}
			*/

bool KVstore::need_rebuild() const
{
    return change_sum > static_cast<int>(group_size) * static_cast<int>(group_size) * 3;
}
void KVstore::clear_change()
{
    change_sum = 0;
}
