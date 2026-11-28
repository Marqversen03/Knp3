#include <iostream>
#include <restinio/all.hpp>
#include <json_dto/pub.hpp>
#include <fstream>
#include <sstream>
#include <restinio/websocket/websocket.hpp>


struct place_t 
{
	place_t() = default;

	place_t(std::string m_placeName_, double m_lat_, double m_lon_)
		: m_placeName{ std::move(m_placeName_) }, 
		m_lat{ std::move(m_lat_) },
		m_lon{ std::move(m_lon_)}
	{}

	template < typename JSON_IO >
	void json_io(JSON_IO & io)
	{
		io
			& json_dto::mandatory("Place name", m_placeName)
			& json_dto::mandatory("Latitude", m_lat)
			& json_dto::mandatory("Longitude", m_lon);
	}

	std::string m_placeName;
	double m_lat;
	double m_lon;
};

struct weatherStation_t  
{
	weatherStation_t() = default;

	weatherStation_t(place_t place_, int ID_ , int humidity_, std::string time_, int date_, double temp_)
		: place{ std::move(place_) }, 
		ID{ std::move(ID_) },
		humidity{ std::move(humidity_)},
		time{ std::move(time_) },
		date{ std::move(date_)},
		temp{ std::move(temp_) }
	{}

	template < typename JSON_IO >
	void json_io(JSON_IO & io)
	{
		io
			& json_dto::mandatory("ID", ID)
			& json_dto::mandatory("Date", date)
			& json_dto::mandatory("Time", time)
			& json_dto::mandatory("Place", place)
			& json_dto::mandatory("Temp", temp)
			& json_dto::mandatory("Humidity", humidity);
	}

	place_t place;
	int ID;
	int humidity;
	std::string time;
	int date;
	double temp;
	
};

using weatherCollection_t = std::vector< weatherStation_t >;

namespace rr = restinio::router;
using router_t = rr::express_router_t<>;

using traits_t = restinio::traits_t<
    restinio::asio_timer_manager_t,
    restinio::single_threaded_ostream_logger_t,
    router_t>;

namespace rws = restinio::websocket::basic;

using ws_registry_t =
    std::map<
        std::uint64_t,
        rws::ws_handle_t>;

class weather_handler_t
{
public:
	explicit weather_handler_t(weatherCollection_t & weathers)
		: m_weathers(weathers)
	{}

	weather_handler_t( const weather_handler_t & ) = delete;
	weather_handler_t( weather_handler_t && ) = delete;

	auto on_weather_list(const restinio::request_handle_t& req, rr::route_params_t) const
	{
		auto resp = init_resp(req->create_response());

		resp.set_body(json_dto::to_json(m_weathers));

		return resp.done();
	}

	auto on_new_weather(const restinio::request_handle_t& req, rr::route_params_t) {
        auto resp = init_resp(req->create_response());
        try
        {
		auto new_data =json_dto::from_json<weatherStation_t>(req->body());

		m_weathers.emplace_back(new_data);

		sendMessage("POST: id = " + std::to_string(new_data.ID));
		}
        catch (const std::exception&)
        {
            mark_as_bad_request(resp);
        }
        return resp.done();
	}
	
	auto on_weather_delete(
		const restinio::request_handle_t& req,
		rr::route_params_t params)
	{
		auto resp = init_resp(req->create_response());

		try
		{
			const auto weatherid =restinio::cast_to<int>(params["id"]);

			auto it = std::find_if(
				m_weathers.begin(),
				m_weathers.end(),
				[&](const auto& weather)
				{
					return weather.ID == weatherid;
				});

			if(it != m_weathers.end())
			{
				m_weathers.erase(it);
				sendMessage("DELETE: id = " + std::to_string(weatherid));
			}
			else
			{
				mark_as_bad_request(resp);
			}
		}
		catch(const std::exception&)
		{
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_weather_update(
		const restinio::request_handle_t& req,
			rr::route_params_t params)
	{
		auto resp = init_resp(req->create_response());

		try
		{
			const auto weatherid = restinio::cast_to<int>(params["id"]);

			auto updatedWeather = json_dto::from_json<weatherStation_t>(req->body());

			bool found = false;

			for(auto& weather : m_weathers)
			{
				if(weather.ID == weatherid)
				{
					sendMessage("PUT: id = " + std::to_string(weatherid));
					weather = updatedWeather;
					found = true;
					break;
				}
			}

			if(!found)
			{
				mark_as_bad_request(resp);
				resp.set_body(
					"No weather with id = "
					+ std::to_string(weatherid));
			}
		}
		catch(const std::exception&)
		{
			mark_as_bad_request(resp);
		}

		return resp.done();
	}

	auto on_weather_get_id(const restinio::request_handle_t& req, rr::route_params_t params) const {
        auto resp = init_resp(req->create_response());
        
        try
        {
            const auto id = restinio::cast_to<int>(params["id"]);
            weatherCollection_t result;
            for (const auto& w : m_weathers)
            {
                if (w.ID == id)
                {
                    result.push_back(w);
                }
            }
            resp.set_body(json_dto::to_json(result));
        }
        catch (const std::exception&)
        {
            mark_as_bad_request(resp);
        }
        
        return resp.done();
	}

	auto on_get_date(const restinio::request_handle_t& req, rr::route_params_t params) const{
		auto resp = init_resp(req->create_response());

        try
        {
            const auto date = restinio::cast_to<int>(params["date"]);
            weatherCollection_t result;
            for (const auto& w : m_weathers)
            {
                if (w.date == date)
                {
                    result.push_back(w);
                }
            }
            resp.set_body(json_dto::to_json(result));
        }
        catch (const std::exception&)
        {
            mark_as_bad_request(resp);
        }

        return resp.done();
	}


	auto on_options(
		const restinio::request_handle_t& req,
		rr::route_params_t)
	{
		auto resp = init_resp(req->create_response());

		resp.append_header(
			restinio::http_field::access_control_allow_methods,
			"GET, POST, PUT, DELETE, OPTIONS");

		resp.append_header(
			restinio::http_field::access_control_allow_headers,
			"content-type");

		return resp.done();
	}


    auto on_get_three(const restinio::request_handle_t& req, rr::route_params_t) const{
        auto resp = init_resp(req->create_response());

        weatherCollection_t result;
        const std::size_t n = m_weathers.size();
        const std::size_t start = (n > 3) ? n - 3 : 0;
        for (std::size_t i = start; i < n; i++)
        {
            result.push_back(m_weathers[i]);
        }

		resp.set_body(json_dto::to_json(result));
        return resp.done();
    }

	auto on_live_update(
    const restinio::request_handle_t& req,
    rr::route_params_t)
{
		if(restinio::http_connection_header_t::upgrade ==
		req->header().connection())
		{
			auto wsh =
			rws::upgrade<traits_t>(*req,rws::activation_t::immediate,
                [this](auto wsh, auto m)
                {
                    if(
                        rws::opcode_t::text_frame == m->opcode() ||
                        rws::opcode_t::binary_frame == m->opcode() ||
                        rws::opcode_t::continuation_frame == m->opcode())
                    {
                        wsh->send_message(*m);
                    }
                    else if(
                        rws::opcode_t::ping_frame == m->opcode())
                    {
                        auto resp = *m;

                        resp.set_opcode(
                            rws::opcode_t::pong_frame);

                        wsh->send_message(resp);
                    }
                    else if(rws::opcode_t::connection_close_frame ==m->opcode())
                    {
                        m_registry.erase(wsh->connection_id());
                    }
                });

        m_registry.emplace(wsh->connection_id(),wsh);

        return restinio::request_accepted();
    }

    return restinio::request_rejected();
}

private:
	weatherCollection_t & m_weathers; 
	ws_registry_t m_registry;
	template < typename RESP >
	static RESP init_resp(RESP resp)
	{
		resp
			.append_header(restinio::http_field::access_control_allow_origin,"*")
			.append_header("Server", "RESTinio sample server /v.0.6")
			.append_header_date_field()
			.append_header("Content-Type", "application/json; charset=utf-8");
		return resp;
	}

	static void mark_as_bad_request(auto & resp)  
	{
		resp.header().status_line(restinio::status_bad_request());
	}

	void sendMessage(std::string message)
	{
		for(auto [k, v] : m_registry)
		{
			v->send_message(
				rws::final_frame,
				rws::opcode_t::text_frame,
				message);
		}
	}


};






//=========================*/
// Router setup
// TODO later: Add new endpoints for your project (HTTP POST, PUT, etc.) - we will learn gradually in lecture KNP module2
//=========================*/
auto server_handler(weatherCollection_t & weathers) //replace book_ .. 
{
	auto router = std::make_unique<router_t>();
	auto handler = std::make_shared<weather_handler_t>(std::ref(weathers));

	auto by = [&](auto method) {
		using namespace std::placeholders;
		return std::bind(method, handler, _1, _2);
	};

	// Example: GET /
	router->http_get("/", by(&weather_handler_t::on_weather_list));  //replace book_ .. 

    router->http_post("/",by(&weather_handler_t::on_new_weather));

    router->http_get("/date/:date",by(&weather_handler_t::on_get_date));

    router->http_get("/three",by(&weather_handler_t::on_get_three));

	router->http_get("/id/:id",by(&weather_handler_t::on_weather_get_id));

	router->http_put("/id/:id",by(&weather_handler_t::on_weather_update));
	
	router->http_delete("/id/:id",by(&weather_handler_t::on_weather_delete));

	router->add_handler(restinio::http_method_options(),"/",by(&weather_handler_t::on_options));

	router->http_get("/chat",by(&weather_handler_t::on_live_update));

	router->add_handler(
		restinio::http_method_options(),
		"/id/:id",
		by(&weather_handler_t::on_options));

	router->add_handler(
		restinio::http_method_options(),
		"/date/:date",
		by(&weather_handler_t::on_options));

	router->add_handler(
		restinio::http_method_options(),
		"/three",
		by(&weather_handler_t::on_options));


	router->http_get("/Klient", [](const auto& req, auto)
	{
		std::ifstream htmlFile("../Klient/weatherKlient.html");

		if(!htmlFile)
		{
			return req->create_response(
				restinio::status_not_found())
				.set_body("Kunne ikke finde weatherKlient.html")
				.done();
		}

		std::stringstream buffer;
		buffer << htmlFile.rdbuf();

		auto resp = req->create_response();

		resp.append_header(
			"Content-Type",
			"text/html; charset=utf-8");

		resp.set_body(buffer.str());

		return resp.done();
	});
	
	router->http_get("/weatherKlient.js", [](const auto& req, auto)
	{
		std::ifstream jsFile("../Klient/weatherKlient.js");

		if(!jsFile)
		{
			return req->create_response(
				restinio::status_not_found())
				.set_body("Kunne ikke finde weatherKlient.js")
				.done();
		}

		std::stringstream buffer;
		buffer << jsFile.rdbuf();

		auto resp = req->create_response();

		resp.append_header(
			"Content-Type",
			"application/javascript");

		resp.set_body(buffer.str());

		return resp.done();
	});

	return router;
}

//=========================*/
// Main entry point
//=========================*/
int main()
{
	using namespace std::chrono;

	try
	{
		weatherCollection_t weather_collection;

		//=========================*/
		// Run server
		// IMPORTANT:
		//   - "0.0.0.0" means server listens on ALL network interfaces.
		//   - Use Pi's IP + port 8080 to connect from another device.
		//=========================*/
		restinio::run(
			restinio::on_this_thread<traits_t>()
				.address("0.0.0.0")   // For Pi: allow access from outside
				.port(8080)           // Default port, change if needed
				.request_handler(server_handler(weather_collection))
				.read_next_http_message_timelimit(10s)
				.write_http_response_timelimit(1s)
				.handle_request_timeout(1s));
	}
	catch(const std::exception & ex)
	{
		std::cerr << "Error: " << ex.what() << std::endl;
		return 1;
	}

	return 0;
}
