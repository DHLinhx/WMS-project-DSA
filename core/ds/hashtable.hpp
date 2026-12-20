#ifndef HASH_TABLE
#define HASH_TABLE

#include <string>

inline int hashkey(int key,int cap){
    int h= key % cap;
    if (h<0) h+=cap;
    return h;
}

inline int hashkey(const std::string& key, int cap){
    long long h=0;
    for (unsigned char c: key){
        h= (h*31+c) % cap;
    }
    return static_cast<int>(h);
}

template <typename K,typename V>
class HashTable{
    private:
    struct Node{
        K key;
        V value;
        Node* next;
    };
    Node** buckets;
    int capacity;
    int count;

    void rehash(int newcap){
        Node** newbuckets=new Node*[newcap];
        for (int i=0;i<newcap; i++){
            newbuckets[i]=nullptr;
        }
        for (int i=0;i<capacity;i++){
            Node* curr=buckets[i];
            while (curr !=nullptr){
                Node* nextNode= curr->next;
                int idx=hashkey(curr->key,newcap);
                curr->next = newbuckets[idx];
                newbuckets[idx]=curr;
                curr=nextNode;
            }
        }
        delete[] buckets;
        buckets = newbuckets;
        capacity = newcap;
    }

    public:
    explicit HashTable(int initialCap = 101)
        : capacity(initialCap > 0 ? initialCap : 101), count(0) {
        buckets = new Node*[capacity];
        for (int i = 0; i < capacity; i++) {
            buckets[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    HashTable(const HashTable&)=delete;
    HashTable& operator=(const HashTable&) = delete;

    void insert(const K& key, const V& value){
    int idx = hashkey(key,capacity);
    Node* curr= buckets[idx];

    while (curr != nullptr){
        if(curr->key == key){
            curr->value = value;
            return;
        }
        curr=curr->next;
    }
    if ((count +1.0)/capacity >0.75){
        rehash(capacity *2 +1);
        idx = hashkey(key,capacity);
    }

    Node* node = new Node{key,value,buckets[idx]};
    buckets[idx] = node;
    count++;
    }

    V* find(const K& key){
        int idx = hashkey(key,capacity);
        Node* curr = buckets[idx];
        while (curr !=nullptr){
            if(curr->key == key){
                return &(curr->value);
            }
            curr=curr->next;
        }
        return nullptr;
    }

    const V* find(const K& key) const {
        int idx = hashkey(key,capacity);
        Node* curr = buckets[idx];
        while (curr !=nullptr){
            if(curr->key == key){
                return &(curr->value);
            }
            curr=curr->next;
        }
        return nullptr;
    }

    bool contains(const K& key) const {
        return find(key) != nullptr; 
    }

    bool remove(const K& key){
        int idx =hashkey(key,capacity);
        Node* curr = buckets[idx];
        Node* prev = nullptr;

        while(curr !=nullptr){
            if (curr-> key == key ){
                if(prev == nullptr){
                    buckets[idx]=curr->next;
                }
                else {prev-> next=curr->next;}
                delete curr;
                count--;
                return true;
            }
            prev=curr;
            curr=curr->next;
        }
        return false;
    }
    void clear(){
        for (int i=0;i<capacity;i++){
            Node* curr = buckets[i];
            while (curr != nullptr){
                Node* nextNode= curr-> next;
                delete curr;
                curr = nextNode;
            }
            buckets[i]=nullptr;
        }
        count = 0;
    }

    template <typename Fn>
    void foreach(Fn&& fn) const{
        for (long long i=0;i<capacity; i++){
            const Node* curr= buckets[i];
            while (curr!=nullptr){
                fn(curr->key,curr->value);
                curr=curr->next;
            }
        }
    }

    int size() const {return count;}
    int bucketcount() const {return capacity;}
    bool empty() const {return count==0;}
    double loadfactor() const {return 1.0 * count/capacity;}
};



#endif