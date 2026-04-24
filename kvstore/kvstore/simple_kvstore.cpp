#include "simple_kvstore.hpp"

bool SimpleKvStore::Get(const GetRequest* req, GetResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!
  mutex_.lock();
  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    res->value = it->second;
  } else {
    mutex_.unlock();
    return false;
  }
  mutex_.unlock();
  return true;
}

bool SimpleKvStore::Put(const PutRequest* req, PutResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  mutex_.lock();
  kv_store_[req->key] = req->value;
  mutex_.unlock();

  return true;
}

bool SimpleKvStore::Append(const AppendRequest* req, AppendResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!
  mutex_.lock();
  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    it->second += req->value;
  } else {
    kv_store_[req->key] = req->value;
  }
  mutex_.unlock();

  return true;
}

bool SimpleKvStore::Delete(const DeleteRequest* req, DeleteResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  mutex_.lock();
  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    res->value = it->second;  
    kv_store_.erase(it);
  } else {
    mutex_.unlock();
    return false;
  }
  mutex_.unlock();
  return true;
}

bool SimpleKvStore::MultiGet(const MultiGetRequest* req,
                             MultiGetResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  mutex_.lock();
  std::vector<std::string> values;

  for (const auto& key : req->keys) {
    if (auto it = kv_store_.find(key); it != kv_store_.end()) {
      values.push_back(it->second);
    } 
  }

  if (values.size() != req->keys.size()) {
    return false;
  }

  res->values = std::move(values);
  mutex_.unlock();
  return true;
}

bool SimpleKvStore::MultiPut(const MultiPutRequest* req, MultiPutResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  mutex_.lock();
  if (req->values.size() != req->keys.size()) {
    return false;
  }

  for (size_t i = 0; i < req->keys.size(); i++) {
    kv_store_[req->keys[i]] = req->values[i];
  }
  mutex_.unlock();
  return true;
}

std::vector<std::string> SimpleKvStore::AllKeys() {
  // TODO (Part A, Step 1 and Step 2): Implement!

  mutex_.lock();
  std::vector<std::string> keys;
  for (const auto& [key, _] : kv_store_) {
    keys.push_back(key);
  }
  mutex_.unlock();

  return keys;
}
