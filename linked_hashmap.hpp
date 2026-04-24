
/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    /**
     * In linked_hashmap, iteration ordering is differ from map,
     * which is the order in which keys were inserted into the map.
     * You should maintain a doubly-linked list running through all
     * of its entries to keep the correct iteration order.
     *
     * Note that insertion order is not affected if a key is re-inserted
     * into the map.
     */
    
template<
	class Key,
	class T,
	class Hash = std::hash<Key>, 
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	// Internal node structure for hash table + linked list
	struct node {
		pair<const Key, T> data;
		node *prev, *next;
		node *bucket_next;
		
		node() : prev(nullptr), next(nullptr), bucket_next(nullptr) {}
		node(const pair<const Key, T> &val) : data(val), prev(nullptr), next(nullptr), bucket_next(nullptr) {}
	};
	
private:
	
	// Hash table
	node **table;
	size_t table_size;
	size_t element_count;
	
	// Doubly linked list head and tail
	node *head, *tail;
	
	// Hash and equality functors
	Hash hash_func;
	Equal equal_func;
	
	// Load factor management
	static const double MAX_LOAD_FACTOR;
	
	// Helper functions
	size_t get_hash(const Key &key) const {
		return hash_func(key) % table_size;
	}
	
	void expand_table() {
		size_t new_size = table_size * 2;
		node **new_table = new node*[new_size];
		for (size_t i = 0; i < new_size; ++i) {
			new_table[i] = nullptr;
		}
		
		// Rehash all elements
		node *current = head;
		while (current != nullptr) {
			size_t new_hash = hash_func(current->data.first) % new_size;
			current->bucket_next = new_table[new_hash];
			new_table[new_hash] = current;
			current = current->next;
		}
		
		delete[] table;
		table = new_table;
		table_size = new_size;
	}
	
	void init() {
		table_size = 16;
		element_count = 0;
		table = new node*[table_size];
		for (size_t i = 0; i < table_size; ++i) {
			table[i] = nullptr;
		}
		head = tail = nullptr;
	}
	
	void clear_all() {
		node *current = head;
		while (current != nullptr) {
			node *next = current->next;
			delete current;
			current = next;
		}
		delete[] table;
		head = tail = nullptr;
		table = nullptr;
		element_count = 0;
		table_size = 0;
	}
	
public:
	/**
	 * the internal type of data.
	 * it should have a default constructor, a copy constructor.
	 * You can use sjtu::linked_hashmap as value_type by typedef.
	 */
	typedef pair<const Key, T> value_type;
 
	/**
	 * see BidirectionalIterator at CppReference for help.
	 *
	 * if there is anything wrong throw invalid_iterator.
	 *     like it = linked_hashmap.begin(); --it;
	 *       or it = linked_hashmap.end(); ++end();
	 */
	class const_iterator;
	class iterator {
	private:
		linked_hashmap *container;
		node *current;
		
		friend class linked_hashmap;
		friend class const_iterator;
		
	public:
		// The following code is written for the C++ type_traits library.
		// Type traits is a C++ feature for describing certain properties of a type.
		// For instance, for an iterator, iterator::value_type is the type that the 
		// iterator points to. 
		// STL algorithms and containers may use these type_traits (e.g. the following 
		// typedef) to work properly. 
		// See these websites for more information:
		// https://en.cppreference.com/w/cpp/header/type_traits
		// About value_type: https://blog.csdn.net/u014299153/article/details/72419713
		// About iterator_category: https://en.cppreference.com/w/cpp/iterator
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::bidirectional_iterator_tag;


		iterator() : container(nullptr), current(nullptr) {}
		iterator(linked_hashmap *c, node *n) : container(c), current(n) {}
		iterator(const iterator &other) : container(other.container), current(other.current) {}
		
		/**
		 * iter++
		 */
		iterator operator++(int) {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			iterator tmp = *this;
			current = current->next;
			return tmp;
		}
		
		/**
		 * ++iter
		 */
		iterator & operator++() {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			current = current->next;
			return *this;
		}
		
		/**
		 * iter--
		 */
		iterator operator--(int) {
			if (container == nullptr || current == container->head) {
				throw invalid_iterator();
			}
			iterator tmp = *this;
			current = current == nullptr ? container->tail : current->prev;
			return tmp;
		}
		
		/**
		 * --iter
		 */
		iterator & operator--() {
			if (container == nullptr || current == container->head) {
				throw invalid_iterator();
			}
			current = current == nullptr ? container->tail : current->prev;
			return *this;
		}
		
		/**
		 * a operator to check whether two iterators are same (pointing to the same memory).
		 */
		value_type & operator*() const {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			return current->data;
		}
		
		bool operator==(const iterator &rhs) const {
			return container == rhs.container && current == rhs.current;
		}
		
		bool operator==(const const_iterator &rhs) const {
			return container == rhs.container && current == rhs.current;
		}
		
		/**
		 * some other operator for iterator.
		 */
		bool operator!=(const iterator &rhs) const {
			return !(*this == rhs);
		}
		
		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
		}

		/**
		 * for the support of it->first. 
		 * See <http://kelvinh.github.io/blog/2013/11/20/overloading-of-member-access-operator-dash-greater-than-symbol-in-cpp/> for help.
		 */
		value_type* operator->() const noexcept {
			return &(current->data);
		}
	};
 
	class const_iterator {
	private:
		const linked_hashmap *container;
		const node *current;
		
		friend class linked_hashmap;
		friend class iterator;
		
	public:
		const_iterator() : container(nullptr), current(nullptr) {}
		const_iterator(const linked_hashmap *c, const node *n) : container(c), current(n) {}
		const_iterator(const const_iterator &other) : container(other.container), current(other.current) {}
		const_iterator(const iterator &other) : container(other.container), current(other.current) {}
		
		const_iterator operator++(int) {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			const_iterator tmp = *this;
			current = current->next;
			return tmp;
		}
		
		const_iterator & operator++() {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			current = current->next;
			return *this;
		}
		
		const_iterator operator--(int) {
			if (container == nullptr || current == container->head) {
				throw invalid_iterator();
			}
			const_iterator tmp = *this;
			current = current == nullptr ? container->tail : current->prev;
			return tmp;
		}
		
		const_iterator & operator--() {
			if (container == nullptr || current == container->head) {
				throw invalid_iterator();
			}
			current = current == nullptr ? container->tail : current->prev;
			return *this;
		}
		
		const value_type & operator*() const {
			if (current == nullptr) {
				throw invalid_iterator();
			}
			return current->data;
		}
		
		bool operator==(const const_iterator &rhs) const {
			return container == rhs.container && current == rhs.current;
		}
		
		bool operator==(const iterator &rhs) const {
			return container == rhs.container && current == rhs.current;
		}
		
		bool operator!=(const const_iterator &rhs) const {
			return !(*this == rhs);
		}
		
		bool operator!=(const iterator &rhs) const {
			return !(*this == rhs);
		}
		
		const value_type* operator->() const noexcept {
			return &(current->data);
		}
	};
 
	/**
	 * two constructors
	 */
	linked_hashmap() {
		init();
	}
	
	linked_hashmap(const linked_hashmap &other) {
		init();
		for (const_iterator it = other.cbegin(); it != other.cend(); ++it) {
			insert(*it);
		}
	}
 
	/**
	 * assignment operator
	 */
	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this != &other) {
			clear_all();
			init();
			for (const_iterator it = other.cbegin(); it != other.cend(); ++it) {
				insert(*it);
			}
		}
		return *this;
	}
 
	/**
	 * Destructors
	 */
	~linked_hashmap() {
		clear_all();
	}
 
	/**
	 * access specified element with bounds checking
	 * Returns a reference to the mapped value of the element with key equivalent to key.
	 * If no such element exists, an exception of type `index_out_of_bound'
	 */
	T & at(const Key &key) {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return current->data.second;
			}
			current = current->bucket_next;
		}
		throw index_out_of_bound();
	}
	
	const T & at(const Key &key) const {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return current->data.second;
			}
			current = current->bucket_next;
		}
		throw index_out_of_bound();
	}
 
	/**
	 * access specified element 
	 * Returns a reference to the value that is mapped to a key equivalent to key,
	 *   performing an insertion if such key does not already exist.
	 */
	T & operator[](const Key &key) {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return current->data.second;
			}
			current = current->bucket_next;
		}
		
		// Insert new element
		value_type new_pair(key, T());
		pair<iterator, bool> result = insert(new_pair);
		return result.first->second;
	}
 
	/**
	 * behave like at() throw index_out_of_bound if such key does not exist.
	 */
	const T & operator[](const Key &key) const {
		return at(key);
	}
 
	/**
	 * return a iterator to the beginning
	 */
	iterator begin() {
		return iterator(this, head);
	}
	
	const_iterator cbegin() const {
		return const_iterator(this, head);
	}
 
	/**
	 * return a iterator to the end
	 * in fact, it returns past-the-end.
	 */
	iterator end() {
		return iterator(this, nullptr);
	}
	
	const_iterator cend() const {
		return const_iterator(this, nullptr);
	}
 
	/**
	 * checks whether the container is empty
	 * return true if empty, otherwise false.
	 */
	bool empty() const {
		return element_count == 0;
	}
 
	/**
	 * returns the number of elements.
	 */
	size_t size() const {
		return element_count;
	}
 
	/**
	 * clears the contents
	 */
	void clear() {
		clear_all();
		init();
	}
 
	/**
	 * insert an element.
	 * return a pair, the first of the pair is
	 *   the iterator to the new element (or the element that prevented the insertion), 
	 *   the second one is true if insert successfully, or false.
	 */
	pair<iterator, bool> insert(const value_type &value) {
		// Check if key already exists
		size_t hash = get_hash(value.first);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, value.first)) {
				return pair<iterator, bool>(iterator(this, current), false);
			}
			current = current->bucket_next;
		}
		
		// Create new node
		node *new_node = new node(value);
		
		// Insert into hash table
		new_node->bucket_next = table[hash];
		table[hash] = new_node;
		
		// Insert into linked list
		if (tail == nullptr) {
			head = tail = new_node;
		} else {
			tail->next = new_node;
			new_node->prev = tail;
			tail = new_node;
		}
		
		element_count++;
		
		// Check if we need to expand
		if (element_count > table_size * MAX_LOAD_FACTOR) {
			expand_table();
		}
		
		return pair<iterator, bool>(iterator(this, new_node), true);
	}
 
	/**
	 * erase the element at pos.
	 *
	 * throw if pos pointed to a bad element (pos == this->end() || pos points an element out of this)
	 */
	void erase(iterator pos) {
		if (pos.container != this || pos.current == nullptr) {
			throw invalid_iterator();
		}
		
		node *to_erase = pos.current;
		
		// Remove from hash table
		size_t hash = get_hash(to_erase->data.first);
		if (table[hash] == to_erase) {
			table[hash] = to_erase->bucket_next;
		} else {
			node *current = table[hash];
			while (current->bucket_next != to_erase) {
				current = current->bucket_next;
			}
			current->bucket_next = to_erase->bucket_next;
		}
		
		// Remove from linked list
		if (to_erase->prev != nullptr) {
			to_erase->prev->next = to_erase->next;
		} else {
			head = to_erase->next;
		}
		
		if (to_erase->next != nullptr) {
			to_erase->next->prev = to_erase->prev;
		} else {
			tail = to_erase->prev;
		}
		
		delete to_erase;
		element_count--;
	}
 
	/**
	 * Returns the number of elements with key 
	 *   that compares equivalent to the specified argument,
	 *   which is either 1 or 0 
	 *     since this container does not allow duplicates.
	 */
	size_t count(const Key &key) const {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return 1;
			}
			current = current->bucket_next;
		}
		return 0;
	}
 
	/**
	 * Finds an element with key equivalent to key.
	 * key value of the element to search for.
	 * Iterator to an element with key equivalent to key.
	 *   If no such element is found, past-the-end (see end()) iterator is returned.
	 */
	iterator find(const Key &key) {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return iterator(this, current);
			}
			current = current->bucket_next;
		}
		return end();
	}
	
	const_iterator find(const Key &key) const {
		size_t hash = get_hash(key);
		node *current = table[hash];
		while (current != nullptr) {
			if (equal_func(current->data.first, key)) {
				return const_iterator(this, current);
			}
			current = current->bucket_next;
		}
		return cend();
	}
};
 
template<class Key, class T, class Hash, class Equal>
const double linked_hashmap<Key, T, Hash, Equal>::MAX_LOAD_FACTOR = 0.75;

}

#endif
