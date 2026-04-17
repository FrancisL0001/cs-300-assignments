#include "simple_kvstore.hpp"

bool SimpleKvStore::Get(const GetRequest* req, GetResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    res->value = it->second;
  } else {
    return false;
  }

  return true;
}

bool SimpleKvStore::Put(const PutRequest* req, PutResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  kv_store_[req->key] = req->value;

  return true;
}

bool SimpleKvStore::Append(const AppendRequest* req, AppendResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    it->second += req->value;
  } else {
    kv_store_[req->key] = req->value;
  }

  return true;
}

bool SimpleKvStore::Delete(const DeleteRequest* req, DeleteResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  if (auto it = kv_store_.find(req->key); it != kv_store_.end()) {
    res->value = it->second;  
    kv_store_.erase(it);
  } else {
    return false;
  }
  return true;
}

bool SimpleKvStore::MultiGet(const MultiGetRequest* req,
                             MultiGetResponse* res) {
  // TODO (Part A, Step 1 and Step 2): Implement!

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
  return true;
}

bool SimpleKvStore::MultiPut(const MultiPutRequest* req, MultiPutResponse*) {
  // TODO (Part A, Step 1 and Step 2): Implement!

  if (req->values.size() != req->keys.size()) {
    return false;
  }

  for (size_t i = 0; i < req->keys.size(); i++) {
    kv_store_[req->keys[i]] = req->values[i];
  }
  return true;
}

std::vector<std::string> SimpleKvStore::AllKeys() {
  // TODO (Part A, Step 1 and Step 2): Implement!

  std::vector<std::string> keys;
  for (const auto& [key, _] : kv_store_) {
    keys.push_back(key);
  }

  return keys;
}
