#include "mongo.h"

#include <iostream>

#include <mongocxx/instance.hpp>
#include <mongocxx/exception/write_exception.hpp>
#include <bsoncxx/json.hpp>

#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>

using namespace std;
using namespace rapidjson;

mongocxx::instance instance{};


Mongo::Mongo( string server, int port)
{
  m_client = mongocxx::client( mongocxx::uri( "mongodb://" + server + ":" + to_string(port)));
}

Mongo::Mongo( string server, string user, string password, string database, int port)
{
  m_client = mongocxx::client( mongocxx::uri( "mongodb://" + user + ":" + password + "@" + server + ":" + to_string(port) + "/" + database));
}

Mongo::~Mongo()
{
}

void Mongo::connect(string database, string collection)
{
  m_database = m_client[database.c_str()];
	if( !collection.empty())
		m_collection = m_database[collection.c_str()];
}

bool Mongo::insert_one( const Document& document, const string collection)
{
	StringBuffer strbuf;
	Writer<StringBuffer> writer(strbuf);
	document.Accept(writer);

	return insert_one( bsoncxx::from_json(strbuf.GetString()).view(), collection);
}

bool Mongo::insert_one(  bsoncxx::document::view view, const string collection)
{
  try
  {
		mongocxx::stdx::optional<mongocxx::result::insert_one> result;
		if( !collection.empty())
	    result = m_database[collection.c_str()].insert_one(view);
		else
			result = m_collection.insert_one(view);
    if( result)
    {
      return true;
    }
  }
  catch( const mongocxx::exception &e)
  {
    cout << e.what() << endl;
  }
  return false;
}

bool Mongo::update_one( const Document& entry, const Document& update, bool create, const string collection)
{

	StringBuffer strbuf, strbuf2;
	Writer<StringBuffer> writer(strbuf), writer2(strbuf2);
	entry.Accept(writer);
	update.Accept(writer2);

	return update_one( bsoncxx::from_json(strbuf.GetString()).view(), bsoncxx::from_json(strbuf2.GetString()).view(), create, collection);
}

bool Mongo::update_one( bsoncxx::document::view entry, bsoncxx::document::view update, bool create, const string collection)
{
  try
  {
    mongocxx::options::update update_options;
    update_options.upsert(create);
    mongocxx::stdx::optional<mongocxx::result::update> result;
		if( !collection.empty())
			result = m_database[collection.c_str()].update_one(entry, update,update_options);
		else
			result = m_collection.update_one(entry, update, update_options);
    if( result)
    {
      return true;
    }
  }
  catch( const mongocxx::exception & e)
  {
    cout << e.what() << endl;
  }
  return false;
}

Document Mongo::find_one( const Document& filter, string collection)
{

	StringBuffer strbuf;
	Writer<StringBuffer> writer(strbuf);
	filter.Accept(writer);

	return find_one( bsoncxx::from_json(strbuf.GetString()).view(), collection);
}

Document Mongo::find_one( bsoncxx::document::view filter, string collection)
{
	Document doc;
	try
	{
		bsoncxx::stdx::optional<bsoncxx::document::value> result;
		if( !collection.empty())
			result = m_database[collection.c_str()].find_one( filter);
		else
			result = m_collection.find_one( filter);
		if( result)
		{
			string content = bsoncxx::to_json(*result);
			doc.Parse( content.c_str(), content.length());
		}
	}
	catch( const mongocxx::exception& e)
	{
		cout << e.what() << endl;
	}
	return doc;
}

