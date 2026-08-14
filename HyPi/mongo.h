#ifndef MONGO_H_
#define MONGO_H_

#include <string>

#include <mongocxx/client.hpp>
#include <bsoncxx/builder/stream/key_context.hpp>

#include <rapidjson/document.h>

using bsoncxx::builder::stream::document;
using bsoncxx::builder::stream::open_document;
using bsoncxx::builder::stream::close_document;
using bsoncxx::builder::stream::open_array;
using bsoncxx::builder::stream::close_array;
using bsoncxx::builder::stream::key_context;
using bsoncxx::builder::stream::finalize;

class Mongo
{
  public:

    Mongo( std::string server, int port=27017);
    Mongo( std::string server, std::string user, std::string passwd, std::string database, int port=27017);
    virtual ~Mongo();

    void connect( std::string database, std::string collection="");

    bool insert_one( const rapidjson::Document& document, const std::string collection = "");
    bool insert_one( bsoncxx::document::view view, const std::string collection = "");

    bool update_one( const rapidjson::Document& item, const rapidjson::Document& update, bool create= false, const std::string collection = "");
    bool update_one( bsoncxx::document::view item, bsoncxx::document::view update, bool create = false, const std::string collection = "");

		rapidjson::Document find_one( bsoncxx::document::view filter, std::string collection = "");
		rapidjson::Document find_one( const rapidjson::Document& filter, std::string collection = "");

  protected:

    mongocxx::client     m_client;
    mongocxx::database   m_database;
    mongocxx::collection m_collection;
};


#endif // MONGO_H_
