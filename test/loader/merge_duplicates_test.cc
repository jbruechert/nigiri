#include "boost/json.hpp"
#include <filesystem>
#include <fstream>
#include "gtest/gtest.h"

#include "utl/to_vec.h"
#include "utl/zip.h"

#include "nigiri/loader/dir.h"
#include "nigiri/loader/gtfs/files.h"
#include "nigiri/loader/gtfs/load_timetable.h"
#include "nigiri/loader/import_context.h"
#include "nigiri/loader/init_finish.h"
#include "nigiri/loader/load.h"
#include "nigiri/rt/gtfsrt_resolve_run.h"
#include "nigiri/timetable.h"
#include "nigiri/timetable_metrics.h"

using namespace nigiri;
using namespace nigiri::loader;
using namespace nigiri::loader::gtfs;
using namespace date;

namespace {

mem_dir rbo500_a_files() {
  return mem_dir::read(R"__(
# trips.txt
"route_id","service_id","trip_id","trip_headsign","trip_short_name","direction_id","block_id","shape_id","wheelchair_accessible","bikes_allowed"
"de:vvo:27-500_3",1171,2593445697,"Hoyerswerda Bahnhof","",0,,50181,0,0
"de:von:27-500_3",1171,2593399070,"Hoyerswerda Bahnhof","",0,,89021,0,0

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type","route_color","route_text_color","route_desc"
"de:vvo:27-500_3",8197,"500","",3,"","",""
"de:von:27-500_3",7874,"500","",3,"","",""

# agency.txt
"agency_id","agency_name","agency_url","agency_timezone","agency_lang","agency_phone"
8197,"RBO-Busverkehr","https://www.delfi.de","Europe/Berlin","",""
7874,"RBO-Bus","https://www.delfi.de","Europe/Berlin","",""

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence","pickup_type","drop_off_type","stop_headsign"
2593445697,9:23:00,9:23:00,"de:14625:7501:0:7",0,0,0,""
2593445697,9:24:00,9:24:00,"de:14625:7500:3:1",1,0,0,""
2593445697,9:27:00,9:27:00,"de:14625:7502:0:1",2,0,0,""
2593445697,9:29:00,9:29:00,"de:14625:7507:0:1",3,0,0,""
2593445697,9:31:00,9:31:00,"de:14625:7578:0:1",4,0,0,""
2593445697,9:33:00,9:33:00,"de:14625:7577:0:1",5,0,0,""
2593445697,9:36:00,9:36:00,"de:14625:7652:0:1",6,0,0,""
2593445697,9:38:00,9:38:00,"de:14625:7661:0:1",7,0,0,""
2593445697,9:40:00,9:40:00,"de:14625:7770:0:1",8,0,0,""
2593445697,9:42:00,9:42:00,"de:14625:7685:0:1",9,0,0,""
2593445697,9:45:00,9:45:00,"de:14625:7687:0:1",10,0,0,""
2593445697,9:46:00,9:46:00,"de:14625:7689:0:1",11,0,0,""
2593445697,9:48:00,9:48:00,"de:14625:7692:0:1",12,0,0,""
2593445697,9:51:00,9:51:00,"de:14625:7733:0:1",13,0,0,""
2593445697,9:54:00,9:54:00,"de:14625:7720:0:1",14,0,0,""
2593445697,9:55:00,9:55:00,"de:14625:7721:0:1",15,0,0,""
2593445697,9:58:00,9:58:00,"de:14625:6969:1:1",16,0,0,""
2593445697,10:01:00,10:01:00,"de:14625:6967:1:1",17,0,0,""
2593445697,10:06:00,10:06:00,"de:14625:6954:1:1",18,0,0,""
2593445697,10:12:00,10:12:00,"de:14625:8063:0:1",19,0,0,""
2593445697,10:16:00,10:16:00,"de:14625:8044:0:1",20,0,0,""
2593445697,10:18:00,10:18:00,"de:14625:8041:1:1",21,0,0,""
2593445697,10:20:00,10:20:00,"de:14625:8010:1:2",22,0,0,""
2593445697,10:23:00,10:23:00,"de:14625:8000:3:3",23,0,0,""
2593399070,9:23:00,9:23:00,"de:14625:7501:0:7_G",0,0,0,""
2593399070,9:24:00,9:24:00,"de:14625:7500:3:1",1,0,0,""
2593399070,9:27:00,9:27:00,"de:14625:7502:0:1_G",2,0,0,""
2593399070,9:29:00,9:29:00,"de:14625:7507:0:1_G",3,0,0,""
2593399070,9:31:00,9:31:00,"de:14625:7578:0:1_G",4,0,0,""
2593399070,9:33:00,9:33:00,"de:14625:7577:0:1_G",5,0,0,""
2593399070,9:36:00,9:36:00,"de:14625:7652:0:1_G",6,0,0,""
2593399070,9:38:00,9:38:00,"de:14625:7661:0:3",7,0,0,""
2593399070,9:40:00,9:40:00,"de:14625:7770:0:1_G",8,0,0,""
2593399070,9:42:00,9:42:00,"de:14625:7685:0:1_G",9,0,0,""
2593399070,9:45:00,9:45:00,"de:14625:7687:0:1_G",10,0,0,""
2593399070,9:46:00,9:46:00,"de:14625:7689:0:1_G",11,0,0,""
2593399070,9:48:00,9:48:00,"de:14625:7692:0:1_G",12,0,0,""
2593399070,9:51:00,9:51:00,"de:14625:7733:0:1",13,0,0,""
2593399070,9:54:00,9:54:00,"de:14625:7720:0:1_G",14,0,0,""
2593399070,9:55:00,9:55:00,"de:14625:7721:0:1_G",15,0,0,""
2593399070,9:58:00,9:58:00,"de:14625:6969:1:1",16,0,0,""
2593399070,10:01:00,10:01:00,"de:14625:6967:1:1",17,0,0,""
2593399070,10:06:00,10:06:00,"de:14625:6954:1:1_G",18,0,0,""
2593399070,10:12:00,10:12:00,"de:14625:8063:0:1_G",19,0,0,""
2593399070,10:16:00,10:16:00,"de:14625:8044:0:1",20,0,0,""
2593399070,10:18:00,10:18:00,"de:14625:8041:0:1",21,0,0,""
2593399070,10:20:00,10:20:00,"de:14625:8010:1:2",22,0,0,""
2593399070,10:23:00,10:23:00,"de:14625:8000:3:3",23,0,0,""

# stops.txt
"stop_id","stop_code","stop_name","stop_desc","stop_lat","stop_lon","location_type","parent_station","wheelchair_boarding","platform_code","level_id"
"de:14625:8000:3:3","","Hoyerswerda Bahnhof","Bus","51.433460000000","14.231371000000",0,,0,"3","2"
"de:14625:8010:1:2","","Hoyerswerda Behördenpark","Haltestelle","51.435196000000","14.245690000000",0,,0,"2","2"
"de:14625:8041:1:1","","Hoyersw. Albert-Einstein-Str.",,"51.438769000000","14.255931000000",0,,0,"",""
"de:14625:8044:0:1","","Hoyerswerda Lausitzer Platz","Hoyerswerda Lausitzer Platz","51.438909000000","14.262749000000",0,,0,"1","2"
"de:14625:8063:0:1","","Hoyerswerda Straße E",,"51.430979000000","14.285477000000",0,,0,"",""
"de:14625:6967:1:1","","Groß Särchen Cafe","Haltestelle","51.365574000000","14.310145000000",0,,0,"1","2"
"de:14625:7721:0:1","","Caminau Kaolinwerk",,"51.337281000000","14.342223000000",0,,0,"",""
"de:14625:6954:1:1","","Maukendorf, B96",,"51.396982000000","14.294828000000",0,,0,"",""
"de:14625:7577:0:1","","Bautzen Hoyerswerdaer Straße",,"51.196612000000","14.409462000000",0,,0,"",""
"de:14625:7689:0:1","","Neudorf (b Neschwitz) B96",,"51.275680000000","14.339798000000",0,,0,"",""
"de:14625:7770:0:1","","Schwarzadler",,"51.236410000000","14.370826000000",0,,0,"",""
"de:14625:6969:1:1","","Wartha (b Königswartha) B 96","Haltestelle","51.350478000000","14.326431000000",0,,0,"1","2"
"de:14625:7685:0:1","","Luga (b Neschwitz) B 96",,"51.247304000000","14.357117000000",0,,0,"",""
"de:14625:7661:0:1","","Cölln Goldene Höhe",,"51.223349000000","14.388262000000",0,,0,"",""
"de:14625:7578:0:1","","Bautzen Abzw Seidau",,"51.191849000000","14.412400000000",0,,0,"",""
"de:14625:7502:0:1","","Bautzen Lauengraben",,"51.179670000000","14.425210000000",0,,0,"",""
"de:14625:7652:0:1","","Kleinwelka Gasthof",,"51.213283000000","14.392942000000",0,,0,"",""
"de:14625:7500:3:1","","Bautzen Bahnhof","Bus","51.173723000000","14.429764000000",0,,0,"1","2"
"de:14625:7501:0:7","","Bautzen August-Bebel-Pl (ZOB)",,"51.177395000000","14.433501000000",0,,0,"",""
"de:14625:7507:0:1","","Bautzen Fiedlerstraße",,"51.181241000000","14.414960000000",0,,0,"",""
"de:14625:7733:0:1","","Königswartha Kirchplatz","Königswartha Kirchplatz","51.309930000000","14.328767000000",0,,0,"1","2"
"de:14625:7692:0:1","","Zescha B 96",,"51.293148000000","14.327994000000",0,,0,"",""
"de:14625:7687:0:1","","Holscha B 96",,"51.266817000000","14.344775000000",0,,0,"",""
"de:14625:7720:0:1","","Caminau Dorf",,"51.328065000000","14.341298000000",0,,0,"",""
"de:14625:8063:0:1_G","","Hoyerswerda Straße E",,"51.430979000000","14.285477000000",0,,0,"",""
"de:14625:6954:1:1_G","","Maukendorf, B96",,"51.396982000000","14.294828000000",0,,0,"",""
"de:14625:7689:0:1_G","","Neudorf (b Neschwitz) B96",,"51.275579000000","14.339825000000",0,,0,"",""
"de:14625:7501:0:7_G","","Bautzen August-Bebel-Pl (ZOB)",,"51.177395000000","14.433501000000",0,,0,"",""
"de:14625:7692:0:1_G","","Zescha B 96",,"51.293098000000","14.328012000000",0,,0,"",""
"de:14625:7685:0:1_G","","Luga (b Neschwitz) B 96",,"51.247191000000","14.357171000000",0,,0,"",""
"de:14625:7770:0:1_G","","Schwarzadler",,"51.236348000000","14.370835000000",0,,0,"",""
"de:14625:7720:0:1_G","","Caminau Dorf",,"51.327913000000","14.341181000000",0,,0,"",""
"de:14625:7502:0:1_G","","Bautzen Lauengraben",,"51.179602000000","14.424958000000",0,,0,"",""
"de:14625:7661:0:3","","Cölln Goldene Höhe",,"51.224749000000","14.386394000000",0,,0,"",""
"de:14625:7577:0:1_G","","Bautzen Hoyerswerdaer Straße",,"51.196443000000","14.409480000000",0,,0,"",""
"de:14625:7578:0:1_G","","Bautzen Abzw Seidau",,"51.191781000000","14.412436000000",0,,0,"",""
"de:14625:7721:0:1_G","","Caminau Kaolinwerk",,"51.337202000000","14.342205000000",0,,0,"",""
"de:14625:7507:0:1_G","","Bautzen Fiedlerstraße",,"51.181100000000","14.415014000000",0,,0,"",""
"de:14625:7652:0:1_G","","Kleinwelka Gasthof",,"51.213204000000","14.392987000000",0,,0,"",""
"de:14625:8041:0:1","","Hoyersw. Albert-Einstein-Str.",,"51.438769000000","14.255931000000",0,,0,"",""
"de:14625:7687:0:1_G","","Holscha B 96",,"51.266778000000","14.344802000000",0,,0,"",""

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
1171,1,1,1,1,1,0,0,20240805,20241214

# calendar_dates.txt
"service_id","date","exception_type"
1171,20240805,2
1171,20240812,2
1171,20240806,2
1171,20240813,2
1171,20240807,2
1171,20241120,2
1171,20240808,2
1171,20241003,2
1171,20241031,2
1171,20240809,2

)__");
}

}  // namespace

TEST(loader, merge_intra_src) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};

  tt.date_range_ = {2024_y / August / 5, 2024_y / December / 14};
  register_special_stations(tt, ctx);
  load_timetable({}, source_idx_t{0}, rbo500_a_files(), tt, ctx);

  ASSERT_TRUE(!tt.bitfields_.empty() &&
              tt.bitfields_[bitfield_idx_t{0U}].none());

  finalize(tt, ctx, true, false);

  for (auto a = transport_idx_t{0U}; a != tt.next_transport_idx(); ++a) {
    for (auto b = transport_idx_t{0U}; b != tt.next_transport_idx(); ++b) {
      if (a != b) {
        EXPECT_TRUE((tt.bitfields_[tt.transport_traffic_days_[a]] &
                     tt.bitfields_[tt.transport_traffic_days_[b]])
                        .none());
      }
    }
  }

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "2593445697";
  auto const [r0, t0] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{0}, td);
  ASSERT_TRUE(r0.valid());

  *td.mutable_trip_id() = "2593399070";
  auto const [r1, t1] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{0}, td);
  ASSERT_TRUE(r1.valid());

  EXPECT_EQ(r0.t_, r1.t_);
  EXPECT_NE(t0, t1);

  for (auto [tr_range_a, tr_range_b] :
       utl::zip(tt.trip_transport_ranges_[trip_idx_t{0U}],
                tt.trip_transport_ranges_[trip_idx_t{1U}])) {
    EXPECT_EQ(tr_range_a.first, tr_range_b.first);
    EXPECT_EQ(tr_range_a.second, tr_range_b.second);
    EXPECT_FALSE(
        tt.bitfields_[tt.transport_traffic_days_[tr_range_a.first]].none());
  }
}

namespace {

mem_dir line1_2593432458_files() {
  return mem_dir::read(R"__(
# trips.txt
"route_id","service_id","trip_id","trip_headsign","trip_short_name","direction_id","block_id","shape_id","wheelchair_accessible","bikes_allowed"
"de:vvo:28-1_3",1194,2593432458,"Hoyerswerda Bahnhof","",0,,49500,0,0

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type","route_color","route_text_color","route_desc"
"de:vvo:28-1_3",8198,"1 (Hoyerswerda)","",3,"","",""

# agency.txt
"agency_id","agency_name","agency_url","agency_timezone","agency_lang","agency_phone"
8198,"VGH Busverkehr","https://www.delfi.de","Europe/Berlin","",""

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence","pickup_type","drop_off_type","stop_headsign"
2593432458,12:56:00,12:56:00,"de:14625:8090:0:1",0,0,0,""
2593432458,12:58:00,12:58:00,"de:14625:8089:0:1",1,0,0,""
2593432458,12:59:00,12:59:00,"de:14625:8088:1:1",2,0,0,""
2593432458,13:01:00,13:01:00,"de:14625:8087:1:1",3,0,0,""
2593432458,13:02:00,13:02:00,"de:14625:8086:1:1",4,0,0,""
2593432458,13:04:00,13:04:00,"de:14625:8077:0:1",5,0,0,""
2593432458,13:06:00,13:06:00,"de:14625:8075:0:1",6,0,0,""
2593432458,13:08:00,13:08:00,"de:14625:8091:0:1",7,0,0,""
2593432458,13:10:00,13:12:00,"de:14625:8044:0:3",8,0,0,""
2593432458,13:14:00,13:14:00,"de:14625:8041:1:1",9,0,0,""
2593432458,13:16:00,13:16:00,"de:14625:8040:0:2",10,0,0,""
2593432458,13:17:00,13:17:00,"de:14625:8021:0:1",11,0,0,""
2593432458,13:18:00,13:18:00,"de:14625:8023:0:1",12,0,0,""
2593432458,13:20:00,13:20:00,"de:14625:8022:0:1",13,0,0,""
2593432458,13:21:00,13:21:00,"de:14625:8020:0:1",14,0,0,""
2593432458,13:22:00,13:22:00,"de:14625:8000:3:1",15,0,0,""

# stops.txt
"stop_id","stop_code","stop_name","stop_desc","stop_lat","stop_lon","location_type","parent_station","wheelchair_boarding","platform_code","level_id"
"de:14625:8000:3:1","","Hoyerswerda Bahnhof","Bus","51.433343000000","14.231317000000",0,,0,"1","2"
"de:14625:8020:0:1","","Hoyerswerda Am Bahnhofsvorpl.",,"51.435051000000","14.232809000000",0,,0,"",""
"de:14625:8022:0:1","","Hoyerswerda Heinrich-Heine-Str",,"51.435566000000","14.238675000000",0,,0,"",""
"de:14625:8023:0:1","","HY Lessinghaus",,"51.436501000000","14.244963000000",0,,0,"",""
"de:14625:8021:0:1","","Hoyerswerda Zoo",,"51.439480000000","14.247496000000",0,,0,"",""
"de:14625:8040:0:2","","Hoyerswerda Am Elsterbogen","Hoyerswerda Am Elsterbogen","51.439637000000","14.251044000000",0,,0,"2","2"
"de:14625:8087:1:1","","Hoyerswerda Cottbuser Tor","Haltestelle","51.453175000000","14.267726000000",0,,0,"1","2"
"de:14625:8089:0:1","","Hoyerswerda Mittelweg",,"51.456679000000","14.261824000000",0,,0,"",""
"de:14625:8041:1:1","","Hoyersw. Albert-Einstein-Str.",,"51.438769000000","14.255931000000",0,,0,"",""
"de:14625:8091:0:1","","Hoyerswerda E.-Weinert-Straße",,"51.438892000000","14.268984000000",0,,0,"",""
"de:14625:8044:0:3","","Hoyerswerda Lausitzer Platz","Hoyerswerda Lausitzer Platz","51.438724000000","14.262983000000",0,,0,"3","2"
"de:14625:8075:0:1","","Hoyersw. von-Stauffenberg-Str.",,"51.443613000000","14.269109000000",0,,0,"",""
"de:14625:8077:0:1","","Hoyerswerda Kühnichter Heide",,"51.447487000000","14.267834000000",0,,0,"",""
"de:14625:8086:1:1","","Hoyerswerda Thomas-Müntzer-Str",,"51.449878000000","14.271831000000",0,,0,"",""
"de:14625:8088:1:1","","Hoyerswerda Käthe-Kollwitz-Str","Haltestelle","51.454977000000","14.263872000000",0,,0,"1","2"
"de:14625:8090:0:1","","Hoyerswerda Am Speicher",,"51.457177000000","14.267205000000",0,,0,"",""

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
1194,1,1,1,1,1,1,0,20240805,20241214

# calendar_dates.txt
"service_id","date","exception_type"
1194,20240805,2
1194,20240812,2
1194,20240806,2
1194,20240813,2
1194,20240807,2
1194,20241120,2
1194,20240808,2
1194,20241003,2
1194,20241031,2
1194,20240809,2
1194,20240810,2

)__");
}

mem_dir line1_2593402613_files() {
  return mem_dir::read(R"__(
# trips.txt
"route_id","service_id","trip_id","trip_headsign","trip_short_name","direction_id","block_id","shape_id","wheelchair_accessible","bikes_allowed"
"de:vvo:28-1_D_3",1194,2593402613,"Hoyerswerda Bahnhof","",0,,89918,0,0

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type","route_color","route_text_color","route_desc"
"de:vvo:28-1_D_3",14223,"1","",3,"","",""

# agency.txt
"agency_id","agency_name","agency_url","agency_timezone","agency_lang","agency_phone"
14223,"VGH-Verkehrsgesellschaft Hoyerswerda","https://www.delfi.de","Europe/Berlin","",""

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence","pickup_type","drop_off_type","stop_headsign"
2593402613,12:56:00,12:56:00,"de:14625:8090:0:1_G",0,0,0,""
2593402613,12:58:00,12:58:00,"de:14625:8089:0:1_G",1,0,0,""
2593402613,12:59:00,12:59:00,"de:14625:8088:1:1",2,0,0,""
2593402613,13:01:00,13:01:00,"de:14625:8087:1:1",3,0,0,""
2593402613,13:03:00,13:03:00,"de:14625:8086:0:1",4,0,0,""
2593402613,13:04:00,13:04:00,"de:14625:8077:0:1_G",5,0,0,""
2593402613,13:06:00,13:06:00,"de:14625:8075:0:1_G",6,0,0,""
2593402613,13:08:00,13:08:00,"de:14625:8091:0:1_G",7,0,0,""
2593402613,13:10:00,13:12:00,"de:14625:8044:0:3",8,0,0,""
2593402613,13:14:00,13:14:00,"de:14625:8041:0:1",9,0,0,""
2593402613,13:16:00,13:16:00,"de:14625:8040:0:1",10,0,0,""
2593402613,13:17:00,13:17:00,"de:14625:8021:0:1_G",11,0,0,""
2593402613,13:18:00,13:18:00,"de:14625:8023:0:1_G",12,0,0,""
2593402613,13:20:00,13:20:00,"de:14625:8022:0:1_G",13,0,0,""
2593402613,13:21:00,13:21:00,"de:14625:8020:0:1_G",14,0,0,""
2593402613,13:22:00,13:22:00,"de:14625:8000:3:1",15,0,0,""

# stops.txt
"stop_id","stop_code","stop_name","stop_desc","stop_lat","stop_lon","location_type","parent_station","wheelchair_boarding","platform_code","level_id"
"de:14625:8000:3:1","","Hoyerswerda Bahnhof","Bus","51.433343000000","14.231317000000",0,,0,"1","2"
"de:14625:8020:0:1_G","","Hoyerswerda Am Bahnhofsvorpl.",,"51.435084000000","14.232755000000",0,,0,"",""
"de:14625:8023:0:1_G","","HY Lessinghaus",,"51.436501000000","14.244954000000",0,,0,"",""
"de:14625:8021:0:1_G","","Hoyerswerda Zoo",,"51.439480000000","14.247496000000",0,,0,"",""
"de:14625:8091:0:1_G","","Hoyerswerda E.-Weinert-Straße",,"51.438892000000","14.268984000000",0,,0,"",""
"de:14625:8077:0:1_G","","Hoyerswerda Kühnichter Heide",,"51.447481000000","14.267834000000",0,,0,"",""
"de:14625:8040:0:1","","Hoyerswerda Am Elsterbogen","Hoyerswerda Am Elsterbogen","51.439816000000","14.250425000000",0,,0,"1","2"
"de:14625:8022:0:1_G","","Hoyerswerda Heinrich-Heine-Str",,"51.435583000000","14.238693000000",0,,0,"",""
"de:14625:8090:0:1_G","","Hoyerswerda Am Speicher",,"51.457177000000","14.267205000000",0,,0,"",""
"de:14625:8044:0:3","","Hoyerswerda Lausitzer Platz","Hoyerswerda Lausitzer Platz","51.438724000000","14.262983000000",0,,0,"3","2"
"de:14625:8075:0:1_G","","Hoyersw. von-Stauffenberg-Str.",,"51.443613000000","14.269109000000",0,,0,"",""
"de:14625:8041:0:1","","Hoyersw. Albert-Einstein-Str.",,"51.438769000000","14.255931000000",0,,0,"",""
"de:14625:8087:1:1","","Hoyerswerda Cottbuser Tor","Haltestelle","51.453175000000","14.267726000000",0,,0,"1","2"
"de:14625:8086:0:1","","Hoyerswerda Thomas-Müntzer-Str",,"51.449878000000","14.271831000000",0,,0,"",""
"de:14625:8088:1:1","","Hoyerswerda Käthe-Kollwitz-Str","Haltestelle","51.454977000000","14.263872000000",0,,0,"1","2"
"de:14625:8089:0:1_G","","Hoyerswerda Mittelweg",,"51.456701000000","14.261788000000",0,,0,"",""

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
1194,1,1,1,0,1,1,0,20240805,20241214

# calendar_dates.txt
"service_id","date","exception_type"
1194,20240805,2
1194,20240812,2
1194,20240806,2
1194,20240813,2
1194,20240807,2
1194,20241120,2
1194,20240808,2
1194,20241003,2
1194,20241031,2
1194,20240809,2
1194,20240810,2

)__");
}

}  // namespace

TEST(loader, merge_inter_src) {
  auto const load = [](timetable& x, import_context& x_ctx) {
    x.date_range_ = {2024_y / August / 5, 2024_y / December / 14};
    register_special_stations(x, x_ctx);
    // 2593432458 and 2593402613 are mostly the same as, except no trips on
    // Thursdays for 2593402613
    load_timetable({}, source_idx_t{0}, line1_2593432458_files(), x, x_ctx);
    load_timetable({}, source_idx_t{1}, line1_2593402613_files(), x, x_ctx);
  };
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};
  load(tt, ctx);

  ASSERT_TRUE(!tt.bitfields_.empty() &&
              tt.bitfields_[bitfield_idx_t{0U}].none());

  // {0}: the second feed's transport days. Feeds and routes only: merging
  // duplicates does not touch the footpaths.
  constexpr auto const kMetricTemplate = std::string_view{
      R"({{"feeds":[)"
      R"({{"idx":0,"firstDay":"2024-08-14","lastDay":"2024-12-13","noLocations":16,"noTrips":1,"transportsXDays":102}},)"
      R"({{"idx":1,"firstDay":"2024-08-14","lastDay":"2024-12-13","noLocations":16,"noTrips":1,"transportsXDays":{0}}})"
      R"(],"noRoutes":2,"profiles":[]}})"};
  auto const metrics = [](timetable const& x) {
    auto m = get_metrics(x);
    m.profiles_ = {};
    return to_str(m, x);
  };
  // No duplicates removed; No transfers on Thursdays for 2593402613
  auto unmerged = timetable{};
  auto unmerged_ctx = loader::import_context{unmerged};
  load(unmerged, unmerged_ctx);
  finalize(unmerged, unmerged_ctx, false, false);
  EXPECT_EQ(fmt::format(kMetricTemplate, 86), metrics(unmerged));
  finalize(tt, ctx, false, true);
  // With duplicates removed; With transfers on Thursdays for both trips
  EXPECT_EQ(fmt::format(kMetricTemplate, 102), metrics(tt));

  for (auto a = transport_idx_t{0U}; a != tt.next_transport_idx(); ++a) {
    for (auto b = transport_idx_t{0U}; b != tt.next_transport_idx(); ++b) {
      if (a != b) {
        EXPECT_TRUE((tt.bitfields_[tt.transport_traffic_days_[a]] &
                     tt.bitfields_[tt.transport_traffic_days_[b]])
                        .none());
      }
    }
  }

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "2593432458";
  auto const [r0, t0] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{0}, td);
  ASSERT_TRUE(r0.valid());

  *td.mutable_trip_id() = "2593402613";
  auto const [r1, t1] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{1}, td);
  ASSERT_TRUE(r1.valid());

  EXPECT_EQ(r0.t_, r1.t_);
  EXPECT_NE(t0, t1);

  for (auto [tr_range_a, tr_range_b] :
       utl::zip(tt.trip_transport_ranges_[trip_idx_t{0U}],
                tt.trip_transport_ranges_[trip_idx_t{1U}])) {
    EXPECT_EQ(tr_range_a.first, tr_range_b.first);
    EXPECT_EQ(tr_range_a.second, tr_range_b.second);
    EXPECT_FALSE(
        tt.bitfields_[tt.transport_traffic_days_[tr_range_a.first]].none());
  }
}

namespace {

// two feeds publishing the same stay-seated service: one block of two trips
// joined at S3, so the resulting transport spans five stops while each trip
// covers only its own half of it
mem_dir stay_seated_files(std::string_view const tag,
                          std::string_view const dates) {
  auto const t = std::string{tag};
  auto const d = std::string{dates};
  return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone
AG_)__" + t + R"__(,Agency )__" +
                       t + R"__(,https://example.com,Europe/Berlin

# calendar_dates.txt
service_id,date,exception_type
)__" + d + R"__(

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_type
R_)__" + t + R"__(,AG_)__" +
                       t + R"__(,1,,3

# stops.txt
stop_id,stop_name,stop_lat,stop_lon
S1_)__" + t + R"__(,Stop 1,49.880015,8.664131
S2_)__" + t + R"__(,Stop 2,49.878166,8.661501
S3_)__" + t + R"__(,Stop 3,49.875208,8.658878
S4_)__" + t + R"__(,Stop 4,49.872985,8.655666
S5_)__" + t + R"__(,Stop 5,49.872714,8.650961

# trips.txt
route_id,service_id,trip_id,block_id
R_)__" + t + R"__(,SVC,T1_)__" +
                       t + R"__(,BLK
R_)__" + t + R"__(,SVC,T2_)__" +
                       t + R"__(,BLK

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence
T1_)__" + t + R"__(,09:00:00,09:00:00,S1_)__" +
                       t + R"__(,1
T1_)__" + t + R"__(,09:10:00,09:10:00,S2_)__" +
                       t + R"__(,2
T1_)__" + t + R"__(,09:20:00,09:20:00,S3_)__" +
                       t + R"__(,3
T2_)__" + t + R"__(,09:20:00,09:20:00,S3_)__" +
                       t + R"__(,1
T2_)__" + t + R"__(,09:30:00,09:30:00,S4_)__" +
                       t + R"__(,2
T2_)__" + t + R"__(,09:40:00,09:40:00,S5_)__" +
                       t + R"__(,3
)__");
}

// the same five-stop run published as a single trip instead of a block, so the
// two feeds disagree about where the run is split
mem_dir unsplit_files(std::string_view const tag,
                      std::string_view const dates) {
  auto const t = std::string{tag};
  auto const d = std::string{dates};
  return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone
AG_)__" + t + R"__(,Agency )__" +
                       t + R"__(,https://example.com,Europe/Berlin

# calendar_dates.txt
service_id,date,exception_type
)__" + d + R"__(

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_type
R_)__" + t + R"__(,AG_)__" +
                       t + R"__(,1,,3

# stops.txt
stop_id,stop_name,stop_lat,stop_lon
S1_)__" + t + R"__(,Stop 1,49.880015,8.664131
S2_)__" + t + R"__(,Stop 2,49.878166,8.661501
S3_)__" + t + R"__(,Stop 3,49.875208,8.658878
S4_)__" + t + R"__(,Stop 4,49.872985,8.655666
S5_)__" + t + R"__(,Stop 5,49.872714,8.650961

# trips.txt
route_id,service_id,trip_id,block_id
R_)__" + t + R"__(,SVC,U_)__" +
                       t + R"__(,

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence
U_)__" + t + R"__(,09:00:00,09:00:00,S1_)__" +
                       t + R"__(,1
U_)__" + t + R"__(,09:10:00,09:10:00,S2_)__" +
                       t + R"__(,2
U_)__" + t + R"__(,09:20:00,09:20:00,S3_)__" +
                       t + R"__(,3
U_)__" + t + R"__(,09:30:00,09:30:00,S4_)__" +
                       t + R"__(,4
U_)__" + t + R"__(,09:40:00,09:40:00,S5_)__" +
                       t + R"__(,5
)__");
}

// two identical trips in one feed, only the attributes of the second differ
mem_dir attr_split_files(std::string_view const bikes_b,
                         std::string_view const pickup_b) {
  auto const b = std::string{bikes_b};
  auto const p = std::string{pickup_b};
  return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone
AG,Agency,https://example.com,Europe/Berlin

# calendar_dates.txt
service_id,date,exception_type
SVC,20240902,1

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_type
R,AG,1,,3

# stops.txt
stop_id,stop_name,stop_lat,stop_lon
S1,Stop 1,49.880015,8.664131
S2,Stop 2,49.878166,8.661501
S3,Stop 3,49.875208,8.658878

# trips.txt
route_id,service_id,trip_id,bikes_allowed
R,SVC,T_A,0
R,SVC,T_B,)__" + b + R"__(

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence,pickup_type
T_A,09:00:00,09:00:00,S1,1,0
T_A,09:10:00,09:10:00,S2,2,0
T_A,09:20:00,09:20:00,S3,3,0
T_B,09:00:00,09:00:00,S1,1,0
T_B,09:10:00,09:10:00,S2,2,)__" +
                       p + R"__(
T_B,09:20:00,09:20:00,S3,3,0
)__");
}

mem_dir rbo500_b_files() {
  return mem_dir::read(R"__(
# trips.txt
"route_id","service_id","trip_id","trip_headsign","trip_short_name","direction_id","block_id","shape_id","wheelchair_accessible","bikes_allowed"
"de:vvo:27-500_3",1171,2593445670,"Bautzen Bahnhof","",1,,50186,0,0
"de:von:27-500_3",1171,2593399038,"Bautzen Bahnhof","",1,,89025,0,0

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type","route_color","route_text_color","route_desc"
"de:vvo:27-500_3",8197,"500","",3,"","",""
"de:von:27-500_3",7874,"500","",3,"","",""

# agency.txt
"agency_id","agency_name","agency_url","agency_timezone","agency_lang","agency_phone"
8197,"RBO-Busverkehr","https://www.delfi.de","Europe/Berlin","",""
7874,"RBO-Bus","https://www.delfi.de","Europe/Berlin","",""

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence","pickup_type","drop_off_type","stop_headsign"
2593445670,12:32:00,12:32:00,"de:14625:8000:3:3",0,0,0,""
2593445670,12:34:00,12:34:00,"de:14625:8010:1:1",1,0,0,""
2593445670,12:36:00,12:36:00,"de:14625:8041:1:2",2,0,0,""
2593445670,12:38:00,12:38:00,"de:14625:8044:0:8",3,0,0,""
2593445670,12:42:00,12:42:00,"de:14625:8063:0:2",4,0,0,""
2593445670,12:48:00,12:48:00,"de:14625:6954:1:2",5,0,0,""
2593445670,12:53:00,12:53:00,"de:14625:6967:1:2",6,0,0,""
2593445670,12:56:00,12:56:00,"de:14625:6969:1:2",7,0,0,""
2593445670,12:58:00,12:58:00,"de:14625:7721:0:2",8,0,0,""
2593445670,13:00:00,13:00:00,"de:14625:7720:0:2",9,0,0,""
2593445670,13:03:00,13:03:00,"de:14625:7733:0:2",10,0,0,""
2593445670,13:05:00,13:05:00,"de:14625:7692:0:2",11,0,0,""
2593445670,13:07:00,13:07:00,"de:14625:7689:0:2",12,0,0,""
2593445670,13:08:00,13:08:00,"de:14625:7687:0:2",13,0,0,""
2593445670,13:11:00,13:11:00,"de:14625:7685:0:2",14,0,0,""
2593445670,13:13:00,13:13:00,"de:14625:7770:0:2",15,0,0,""
2593445670,13:15:00,13:15:00,"de:14625:7661:0:2",16,0,0,""
2593445670,13:17:00,13:17:00,"de:14625:7652:0:2",17,0,0,""
2593445670,13:19:00,13:19:00,"de:14625:7577:0:2",18,0,0,""
2593445670,13:20:00,13:20:00,"de:14625:7578:0:2",19,0,0,""
2593445670,13:23:00,13:23:00,"de:14625:7507:0:2",20,0,0,""
2593445670,13:26:00,13:26:00,"de:14625:7502:0:2",21,0,0,""
2593445670,13:28:00,13:28:00,"de:14625:7555:0:2",22,0,0,""
2593445670,13:30:00,13:30:00,"de:14625:7501:0:9",23,0,0,""
2593445670,13:31:00,13:31:00,"de:14625:7500:3:1",24,0,0,""
2593399038,12:32:00,12:32:00,"de:14625:8000:3:3",0,0,0,""
2593399038,12:34:00,12:34:00,"de:14625:8010:1:1",1,0,0,""
2593399038,12:36:00,12:36:00,"de:14625:8041:0:2",2,0,0,""
2593399038,12:38:00,12:38:00,"de:14625:8044:0:8",3,0,0,""
2593399038,12:42:00,12:42:00,"de:14625:8063:0:2_G",4,0,0,""
2593399038,12:48:00,12:48:00,"de:14625:6954:1:2_G",5,0,0,""
2593399038,12:53:00,12:53:00,"de:14625:6967:1:2",6,0,0,""
2593399038,12:56:00,12:56:00,"de:14625:6969:1:2",7,0,0,""
2593399038,12:58:00,12:58:00,"de:14625:7721:0:2_G",8,0,0,""
2593399038,13:00:00,13:00:00,"de:14625:7720:0:2_G",9,0,0,""
2593399038,13:03:00,13:03:00,"de:14625:7733:0:2",10,0,0,""
2593399038,13:05:00,13:05:00,"de:14625:7692:0:2_G",11,0,0,""
2593399038,13:07:00,13:07:00,"de:14625:7689:0:2_G",12,0,0,""
2593399038,13:08:00,13:08:00,"de:14625:7687:0:2_G",13,0,0,""
2593399038,13:11:00,13:11:00,"de:14625:7685:0:2_G",14,0,0,""
2593399038,13:13:00,13:13:00,"de:14625:7770:0:2_G",15,0,0,""
2593399038,13:15:00,13:15:00,"de:14625:7661:0:4",16,0,0,""
2593399038,13:17:00,13:17:00,"de:14625:7652:0:2_G",17,0,0,""
2593399038,13:19:00,13:19:00,"de:14625:7577:0:2_G",18,0,0,""
2593399038,13:20:00,13:20:00,"de:14625:7578:0:2_G",19,0,0,""
2593399038,13:23:00,13:23:00,"de:14625:7507:0:2_G",20,0,0,""
2593399038,13:26:00,13:26:00,"de:14625:7502:0:2_G",21,0,0,""
2593399038,13:28:00,13:28:00,"de:14625:7555:0:2_G",22,0,0,""
2593399038,13:30:00,13:30:00,"de:14625:7501:0:9_G",23,0,0,""
2593399038,13:31:00,13:31:00,"de:14625:7500:3:1",24,0,0,""

# stops.txt
"stop_id","stop_code","stop_name","stop_desc","stop_lat","stop_lon","location_type","parent_station","wheelchair_boarding","platform_code","level_id"
"de:14625:7500:3:1","","Bautzen Bahnhof","Bus","51.173723000000","14.429764000000",0,,0,"1","2"
"de:14625:7501:0:9","","Bautzen August-Bebel-Pl (ZOB)",,"51.177017000000","14.433968000000",0,,0,"",""
"de:14625:7507:0:2","","Bautzen Fiedlerstraße",,"51.180633000000","14.415202000000",0,,0,"",""
"de:14625:7577:0:2","","Bautzen Hoyerswerdaer Straße",,"51.196189000000","14.409480000000",0,,0,"",""
"de:14625:7652:0:2","","Kleinwelka Gasthof",,"51.212827000000","14.393418000000",0,,0,"",""
"de:14625:7661:0:2","","Cölln Goldene Höhe",,"51.223225000000","14.388289000000",0,,0,"",""
"de:14625:7770:0:2","","Schwarzadler",,"51.235145000000","14.372020000000",0,,0,"",""
"de:14625:7555:0:2","","Bautzen Taucherstraße/Friedhof",,"51.180492000000","14.437436000000",0,,0,"",""
"de:14625:7502:0:2","","Bautzen Lauengraben",,"51.179698000000","14.425955000000",0,,0,"",""
"de:14625:7685:0:2","","Luga (b Neschwitz) B 96",,"51.247967000000","14.356273000000",0,,0,"",""
"de:14625:7687:0:2","","Holscha B 96",,"51.266941000000","14.344837000000",0,,0,"",""
"de:14625:7689:0:2","","Neudorf (b Neschwitz) B96",,"51.275427000000","14.339807000000",0,,0,"",""
"de:14625:7733:0:2","","Königswartha Kirchplatz","Königswartha Kirchplatz","51.309672000000","14.328452000000",0,,0,"2","2"
"de:14625:8041:1:2","","Hoyersw. Albert-Einstein-Str.",,"51.438741000000","14.256093000000",0,,0,"",""
"de:14625:8010:1:1","","Hoyerswerda Behördenpark","Haltestelle","51.435135000000","14.246202000000",0,,0,"1","2"
"de:14625:6969:1:2","","Wartha (b Königswartha) B 96","Haltestelle","51.350254000000","14.326395000000",0,,0,"2","2"
"de:14625:7578:0:2","","Bautzen Abzw Seidau",,"51.192108000000","14.411555000000",0,,0,"",""
"de:14625:7721:0:2","","Caminau Kaolinwerk",,"51.336983000000","14.342116000000",0,,0,"",""
"de:14625:6954:1:2","","Maukendorf, B96",,"51.396848000000","14.294685000000",0,,0,"",""
"de:14625:7720:0:2","","Caminau Dorf",,"51.327851000000","14.341118000000",0,,0,"",""
"de:14625:6967:1:2","","Groß Särchen Cafe","Haltestelle","51.365288000000","14.310243000000",0,,0,"2","2"
"de:14625:8063:0:2","","Hoyerswerda Straße E",,"51.430806000000","14.285944000000",0,,0,"",""
"de:14625:8044:0:8","","Hoyerswerda Lausitzer Platz","Hoyerswerda Lausitzer Platz","51.438416000000","14.263486000000",0,,0,"8","2"
"de:14625:7692:0:2","","Zescha B 96",,"51.292294000000","14.328138000000",0,,0,"",""
"de:14625:8000:3:3","","Hoyerswerda Bahnhof","Bus","51.433460000000","14.231371000000",0,,0,"3","2"
"de:14625:7501:0:9_G","","Bautzen August-Bebel-Pl (ZOB)",,"51.177006000000","14.433986000000",0,,0,"",""
"de:14625:7507:0:2_G","","Bautzen Fiedlerstraße",,"51.180734000000","14.415077000000",0,,0,"",""
"de:14625:7577:0:2_G","","Bautzen Hoyerswerdaer Straße",,"51.196330000000","14.409372000000",0,,0,"",""
"de:14625:7652:0:2_G","","Kleinwelka Gasthof",,"51.212832000000","14.393337000000",0,,0,"",""
"de:14625:7661:0:4","","Cölln Goldene Höhe",,"51.223630000000","14.387202000000",0,,0,"",""
"de:14625:8041:0:2","","Hoyersw. Albert-Einstein-Str.",,"51.438696000000","14.256057000000",0,,0,"",""
"de:14625:6954:1:2_G","","Maukendorf, B96",,"51.396848000000","14.294685000000",0,,0,"",""
"de:14625:7685:0:2_G","","Luga (b Neschwitz) B 96",,"51.248051000000","14.356183000000",0,,0,"",""
"de:14625:7502:0:2_G","","Bautzen Lauengraben",,"51.179692000000","14.425848000000",0,,0,"",""
"de:14625:7687:0:2_G","","Holscha B 96",,"51.266963000000","14.344748000000",0,,0,"",""
"de:14625:7689:0:2_G","","Neudorf (b Neschwitz) B96",,"51.275545000000","14.339726000000",0,,0,"",""
"de:14625:7578:0:2_G","","Bautzen Abzw Seidau",,"51.192114000000","14.411474000000",0,,0,"",""
"de:14625:7692:0:2_G","","Zescha B 96",,"51.292396000000","14.328066000000",0,,0,"",""
"de:14625:7721:0:2_G","","Caminau Kaolinwerk",,"51.337006000000","14.342080000000",0,,0,"",""
"de:14625:7770:0:2_G","","Schwarzadler",,"51.235207000000","14.371913000000",0,,0,"",""
"de:14625:7720:0:2_G","","Caminau Dorf",,"51.327896000000","14.341029000000",0,,0,"",""
"de:14625:7555:0:2_G","","Bautzen Taucherstraße/Friedhof",,"51.180503000000","14.437472000000",0,,0,"",""
"de:14625:8063:0:2_G","","Hoyerswerda Straße E",,"51.430806000000","14.285944000000",0,,0,"",""

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
1171,1,1,1,1,1,0,0,20240805,20241214

# calendar_dates.txt
"service_id","date","exception_type"
1171,20240805,2
1171,20240812,2
1171,20240806,2
1171,20240813,2
1171,20240807,2
1171,20241120,2
1171,20240808,2
1171,20241003,2
1171,20241031,2
1171,20240809,2

)__");
}

}  // namespace

TEST(loader, merge_reflexive_matching) {
  timetable tt;
  auto ctx = loader::import_context{tt};
  register_special_stations(tt, ctx);
  tt.date_range_ = {2024_y / August / 5, 2024_y / December / 14};
  auto const src_idx = source_idx_t{0};
  load_timetable({}, src_idx, rbo500_b_files(), tt, ctx);

  ASSERT_TRUE(!tt.bitfields_.empty() &&
              tt.bitfields_[bitfield_idx_t{0U}].none());

  finalize(tt, ctx, true, false);

  for (auto a = transport_idx_t{0U}; a != tt.next_transport_idx(); ++a) {
    for (auto b = transport_idx_t{0U}; b != tt.next_transport_idx(); ++b) {
      if (a != b) {
        EXPECT_TRUE((tt.bitfields_[tt.transport_traffic_days_[a]] &
                     tt.bitfields_[tt.transport_traffic_days_[b]])
                        .none());
      }
    }
  }

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "2593445670";
  auto const [r0, t0] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{0}, td);
  ASSERT_TRUE(r0.valid());

  *td.mutable_trip_id() = "2593399038";
  auto const [r1, t1] = rt::gtfsrt_resolve_run(
      date::sys_days{2024_y / September / 3}, tt, nullptr, source_idx_t{0}, td);
  ASSERT_TRUE(r1.valid());

  EXPECT_EQ(r0.t_, r1.t_);
  EXPECT_NE(t0, t1);

  for (auto [tr_range_a, tr_range_b] :
       utl::zip(tt.trip_transport_ranges_[trip_idx_t{0U}],
                tt.trip_transport_ranges_[trip_idx_t{1U}])) {
    EXPECT_EQ(tr_range_a.first, tr_range_b.first);
    EXPECT_EQ(tr_range_a.second, tr_range_b.second);
    EXPECT_FALSE(
        tt.bitfields_[tt.transport_traffic_days_[tr_range_a.first]].none());
  }
}

// merging must not rewrite a trip's stop range: a stay-seated trip covers only
// part of the transport, and gtfsrt_resolve_run identifies it by the departure
// at stop_range.from_
TEST(loader, merge_stay_seated_keeps_stop_range) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};
  tt.date_range_ = {2024_y / September / 1, 2024_y / September / 6};
  register_special_stations(tt, ctx);
  load_timetable({}, source_idx_t{0},
                 stay_seated_files("a", "SVC,20240902,1\nSVC,20240903,1"), tt,
                 ctx);
  load_timetable({}, source_idx_t{1},
                 stay_seated_files("b", "SVC,20240903,1\nSVC,20240904,1"), tt,
                 ctx);

  // the fixture is only meaningful if a trip really starts mid-transport
  auto n_mid_route = 0U;
  for (auto trp = trip_idx_t{0U}; trp != ctx.trip_transport_ranges_.size();
       ++trp) {
    for (auto const& [t, r] : ctx.trip_transport_ranges_[trp]) {
      if (r.from_ != 0U) {
        ++n_mid_route;
      }
    }
  }
  ASSERT_NE(0U, n_mid_route) << "fixture did not produce a stay-seated block";

  finalize(tt, ctx, false, true);

  auto n_extra = 0U;
  for (auto trp = trip_idx_t{0U}; trp != tt.trip_transport_ranges_.size();
       ++trp) {
    n_extra +=
        static_cast<unsigned>(tt.trip_transport_ranges_[trp].size()) - 1U;
  }
  ASSERT_NE(0U, n_extra) << "no trip was pointed at a second transport";

  for (auto trp = trip_idx_t{0U}; trp != tt.trip_transport_ranges_.size();
       ++trp) {
    auto const ranges = tt.trip_transport_ranges_[trp];
    if (ranges.empty()) {
      continue;
    }
    auto const expected = ranges[0].second;
    for (auto const& [t, r] : ranges) {
      EXPECT_EQ(expected, r)
          << "trip " << to_idx(trp) << " points at transport " << to_idx(t)
          << " with a different part of the run";
    }
  }
}

// one feed splits the run into a stay-seated block, the other publishes it
// whole. the stop ranges are indices into a stop sequence both transports
// share, so each trip keeps its own part no matter how the other feed splits.
TEST(loader, merge_stay_seated_different_split) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};
  tt.date_range_ = {2024_y / September / 1, 2024_y / September / 6};
  register_special_stations(tt, ctx);
  load_timetable({}, source_idx_t{0},
                 stay_seated_files("a", "SVC,20240902,1\nSVC,20240903,1"), tt,
                 ctx);
  load_timetable({}, source_idx_t{1},
                 unsplit_files("b", "SVC,20240903,1\nSVC,20240904,1"), tt, ctx);

  auto const range_of = [&](trip_idx_t const trp) {
    return ctx.trip_transport_ranges_[trp][0].second;
  };
  auto const before = utl::to_vec(
      interval{trip_idx_t{0U}, trip_idx_t{ctx.trip_transport_ranges_.size()}},
      range_of);

  finalize(tt, ctx, false, true);

  // the merge has to have actually pointed a trip at the other transport,
  // otherwise this proves nothing
  auto n_extra = 0U;
  for (auto trp = trip_idx_t{0U}; trp != tt.trip_transport_ranges_.size();
       ++trp) {
    n_extra +=
        static_cast<unsigned>(tt.trip_transport_ranges_[trp].size()) - 1U;
  }
  ASSERT_NE(0U, n_extra) << "no trip was pointed at a second transport";

  for (auto trp = trip_idx_t{0U}; trp != tt.trip_transport_ranges_.size();
       ++trp) {
    for (auto const& [t, r] : tt.trip_transport_ranges_[trp]) {
      EXPECT_EQ(before[to_idx(trp)], r)
          << "trip " << to_idx(trp) << " changed its part of the run";
    }
  }
}

// the JSON dump has to be valid and carry the per-feed and per-agency numbers
TEST(loader, merge_stats_json) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};
  tt.date_range_ = {2024_y / September / 1, 2024_y / September / 6};
  register_special_stations(tt, ctx);
  load_timetable({}, source_idx_t{0},
                 stay_seated_files("a", "SVC,20240902,1\nSVC,20240903,1"), tt,
                 ctx);
  load_timetable({}, source_idx_t{1},
                 unsplit_files("b", "SVC,20240903,1\nSVC,20240904,1"), tt, ctx);

  // relative to the test's working directory: a fixed name in the shared
  // temp dir is owned by whoever runs the suite on this machine first
  auto const dir = std::filesystem::path{"nigiri_merge_stats"};
  std::filesystem::remove_all(dir);

  auto opt = finalize_options{};
  opt.merge_dupes_intra_src_ = false;
  opt.merge_dupes_inter_src_ = true;
  opt.merge_stats_dir_ = dir;
  opt.src_tags_ = {"feed-a", "feed-b"};
  finalize(tt, ctx, opt);

  auto const out = dir / "merge_stats.json";
  ASSERT_TRUE(std::filesystem::exists(out));
  ASSERT_TRUE(std::filesystem::exists(dir / "merge_stats.html"));
  auto const doc = boost::json::parse(
      std::string{std::istreambuf_iterator<char>{
                      *std::make_unique<std::ifstream>(out).get()},
                  std::istreambuf_iterator<char>{}});
  auto const& o = doc.as_object();
  EXPECT_TRUE(o.contains("merges"));
  EXPECT_TRUE(o.contains("sources"));
  EXPECT_TRUE(o.contains("source_pairs"));
  EXPECT_TRUE(o.contains("providers"));
  EXPECT_TRUE(o.contains("provider_pairs"));
  EXPECT_NE(0U, o.at("merges").to_number<std::uint32_t>());
  EXPECT_EQ(2U, o.at("sources").as_array().size());
  EXPECT_FALSE(o.at("source_pairs").as_array().empty());
  EXPECT_FALSE(o.at("providers").as_array().empty());

  // feeds are named by their tag, never by a bare index
  EXPECT_EQ("feed-a", o.at("sources").as_array()[0].at("src").as_string());
  EXPECT_EQ("feed-b", o.at("sources").as_array()[1].at("src").as_string());
  for (auto const& e : o.at("source_pairs").as_array()) {
    EXPECT_TRUE(e.at("a").as_string() == "feed-a" ||
                e.at("a").as_string() == "feed-b");
  }
}

TEST(loader, merge_inter_src_subset) {
  auto subsection_files = [] {
    return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone
AG_a,Agency a,https://example.com,Europe/Berlin

# calendar_dates.txt
service_id,date,exception_type
SVC,20240903,1

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_type
R_a,AG_a,1,,3

# stops.txt
stop_id,stop_name,stop_lat,stop_lon
S2_a,Stop 2,49.878166,8.661501
S3_a,Stop 3,49.875208,8.658878
S4_a,Stop 4,49.872985,8.655666

# trips.txt
route_id,service_id,trip_id,block_id
R_a,SVC,U_a,

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence
U_a,09:10:00,09:10:00,S2_a,1
U_a,09:20:00,09:20:00,S3_a,2
U_a,09:30:00,09:30:00,S4_a,3
)__");
  };

  auto tt = timetable{};
  auto ctx = loader::import_context{tt};
  tt.date_range_ = {2024_y / September / 1, 2024_y / September / 6};
  register_special_stations(tt, ctx);

  load_timetable({}, source_idx_t{0}, subsection_files(), tt, ctx);
  load_timetable({}, source_idx_t{1},
                 unsplit_files("b", "SVC,20240903,1\nSVC,20240904,1"), tt, ctx);

  auto opts = vector_map<source_idx_t, src_merge_options_t>{
      src_merge_options_t{.merge_subsections = true},
      src_merge_options_t{.merge_subsections = false}};
  finalize(tt, ctx, finalize_options{.src_merge_options_ = opts});

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "U_a";
  auto const subset_run =
      rt::gtfsrt_resolve_run(date::sys_days{2024_y / September / 3}, tt,
                             nullptr, source_idx_t{0}, td)
          .first;
  ASSERT_TRUE(subset_run.valid());

  *td.mutable_trip_id() = "U_b";
  auto const superset_run =
      rt::gtfsrt_resolve_run(date::sys_days{2024_y / September / 3}, tt,
                             nullptr, source_idx_t{1}, td)
          .first;
  ASSERT_TRUE(superset_run.valid());

  // Both trips resolve to the same underlying transport.
  EXPECT_EQ(subset_run.t_.t_idx_, superset_run.t_.t_idx_);

  // The subsection occupies stops 1..3 of the five-stop superset.
  EXPECT_EQ(subset_run.stop_range_,
            (interval<stop_idx_t>{stop_idx_t{1U}, stop_idx_t{4U}}));
  EXPECT_EQ(superset_run.stop_range_,
            (interval<stop_idx_t>{stop_idx_t{0U}, stop_idx_t{5U}}));

  // The superset trip must remain active on its additional service date.
  auto const extra_run =
      rt::gtfsrt_resolve_run(date::sys_days{2024_y / September / 4}, tt,
                             nullptr, source_idx_t{1}, td)
          .first;
  ASSERT_TRUE(extra_run.valid());

  EXPECT_EQ(extra_run.t_.t_idx_, superset_run.t_.t_idx_);
  EXPECT_EQ(extra_run.stop_range_, superset_run.stop_range_);
}

mem_dir ro_railway_files() {
  return mem_dir::read(R"__(
# agency.txt
"agency_id","agency_name","agency_url","agency_timezone"
"6100826","CFR Călători","https://www.cfrcalatori.ro","Europe/Bucharest"

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type"
"rorailwaygtfs_74","6100826","IR 74","Cluj Napoca - Lokoshaza",103

# trips.txt
"route_id","service_id","trip_id","trip_short_name"
"rorailwaygtfs_74","svc","20261207_10:00_rorailwaygtfs_2025-74","IR 74"

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
"svc",1,1,1,1,1,1,1,20261207,20261207

# stops.txt
"stop_id","stop_name","stop_lat","stop_lon"
"rorailwaygtfs_32015","Cluj Napoca",46.784626,23.586168
"rorailwaygtfs_31827","Câmpia Turzii",46.547188,23.879402
"rorailwaygtfs_31774","Războieni",46.411766,23.881636
"rorailwaygtfs_31695","Aiud Hm.",46.312637,23.735030
"rorailwaygtfs_31645","Teiuș",46.202755,23.690544
"rorailwaygtfs_23038","Alba Iulia",46.056255,23.576962
"rorailwaygtfs_21028","Vințu de Jos",45.988922,23.498295
"rorailwaygtfs_21157","Orăștie Hm.",45.861540,23.209965
"rorailwaygtfs_21236","Simeria",45.846466,23.014110
"rorailwaygtfs_21286","Deva",45.884403,22.910559
"rorailwaygtfs_21406","Ilia",45.940025,22.659063
"rorailwaygtfs_21559","Săvârșin",46.007774,22.233473
"rorailwaygtfs_21705","Radna",46.094944,21.692564
"rorailwaygtfs_21834","Arad",46.189575,21.325193
"rorailwaygtfs_21925","Curtici",46.340893,21.297935
"rorailwaygtfs_09461","Lokoshaza",46.432480,21.237755

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence"
"20261207_10:00_rorailwaygtfs_2025-74",10:00:00,10:00:00,"rorailwaygtfs_32015",0
"20261207_10:00_rorailwaygtfs_2025-74",10:58:00,10:59:00,"rorailwaygtfs_31827",1
"20261207_10:00_rorailwaygtfs_2025-74",11:16:00,11:17:00,"rorailwaygtfs_31774",2
"20261207_10:00_rorailwaygtfs_2025-74",11:38:00,11:39:00,"rorailwaygtfs_31695",3
"20261207_10:00_rorailwaygtfs_2025-74",11:51:00,11:56:00,"rorailwaygtfs_31645",4
"20261207_10:00_rorailwaygtfs_2025-74",12:14:00,12:16:00,"rorailwaygtfs_23038",5
"20261207_10:00_rorailwaygtfs_2025-74",12:24:00,12:25:00,"rorailwaygtfs_21028",6
"20261207_10:00_rorailwaygtfs_2025-74",12:43:00,12:44:00,"rorailwaygtfs_21157",7
"20261207_10:00_rorailwaygtfs_2025-74",12:57:00,13:30:00,"rorailwaygtfs_21236",8
"20261207_10:00_rorailwaygtfs_2025-74",13:39:00,13:40:00,"rorailwaygtfs_21286",9
"20261207_10:00_rorailwaygtfs_2025-74",13:57:00,13:58:00,"rorailwaygtfs_21406",10
"20261207_10:00_rorailwaygtfs_2025-74",14:51:00,14:55:00,"rorailwaygtfs_21559",11
"20261207_10:00_rorailwaygtfs_2025-74",15:28:00,15:29:00,"rorailwaygtfs_21705",12
"20261207_10:00_rorailwaygtfs_2025-74",15:53:00,16:01:00,"rorailwaygtfs_21834",13
"20261207_10:00_rorailwaygtfs_2025-74",16:14:00,16:16:00,"rorailwaygtfs_21925",14
"20261207_10:00_rorailwaygtfs_2025-74",16:26:00,16:26:00,"rorailwaygtfs_09461",15
)__");
}

mem_dir mav_files() {
  return mem_dir::read(R"__(
# agency.txt
"agency_id","agency_name","agency_url","agency_timezone"
"mav","MÁV","https://www.mavcsoport.hu","Europe/Budapest"

# routes.txt
"route_id","agency_id","route_short_name","route_long_name","route_type"
"mav_1:E36166460","mav","IC 74","Cluj Napoca - Budapest-Keleti",2

# trips.txt
"route_id","service_id","trip_id","trip_short_name"
"mav_1:E36166460","svc","20261207_09:00_mav_1:36166460","InterCity 74"

# calendar.txt
"service_id","monday","tuesday","wednesday","thursday","friday","saturday","sunday","start_date","end_date"
"svc",1,1,1,1,1,1,1,20261207,20261207

# stops.txt
"stop_id","stop_name","stop_lat","stop_lon"
"mav_1:005332015_0","Cluj Napoca",46.7850000,23.5872210
"mav_1:005331827_0","Campia Turzii",46.5469440,23.8791680
"mav_1:005331774_0","Războieni",46.4116670,23.8813900
"mav_1:005331695_0","Aiud",46.3125000,23.7350000
"mav_1:005331645_0","Teius",46.2027780,23.6908320
"mav_1:005323038_0","Alba Iulia",46.0561100,23.5763900
"mav_1:005321028_0","Vintu De Jos",45.9891660,23.4980560
"mav_1:005321157_0","Orastie",45.8613900,23.2100000
"mav_1:005321236_0","Simeria",45.8463900,23.0144440
"mav_1:005321286_0","Deva",45.8838900,22.9094450
"mav_1:005321406_0","Ilia",45.9397200,22.6572230
"mav_1:005321559_0","Savirsin",46.0077800,22.2325000
"mav_1:005321705_0","Radna",46.0947230,21.6963880
"mav_1:005321834_0","Arad",46.1888900,21.3241670
"mav_1:005321925_0","Curtici",46.3408300,21.2977770
"mav_1:005518069_0","Lőkösháza",46.4322200,21.2375000
"mav_1:005518051_0","Kétegyháza",46.5325000,21.1719440
"mav_1:005518036_0","Békéscsaba",46.6697240,21.0816670
"mav_1:005517897_0","Murony",46.7569430,21.0380550
"mav_1:005517889_0","Mezőberény",46.8147200,21.0130560
"mav_1:005517863_0","Gyoma",46.9258350,20.8216670
"mav_1:005517848_0","Mezőtúr",47.0125000,20.6227780
"mav_1:005517822_0","Kétpó",47.0769420,20.4877780
"mav_1:005513748_0","Szolnok",47.1791700,20.1758330
"mav_1:005510017_0","Budapest-Keleti",47.5002800,19.0841670

# stop_times.txt
"trip_id","arrival_time","departure_time","stop_id","stop_sequence"
"20261207_09:00_mav_1:36166460",,"09:00:00","mav_1:005332015_0",1
"20261207_09:00_mav_1:36166460","09:58:00","09:59:00","mav_1:005331827_0",2
"20261207_09:00_mav_1:36166460","10:16:00","10:17:00","mav_1:005331774_0",3
"20261207_09:00_mav_1:36166460","10:38:00","10:39:00","mav_1:005331695_0",4
"20261207_09:00_mav_1:36166460","10:51:00","10:56:00","mav_1:005331645_0",5
"20261207_09:00_mav_1:36166460","11:14:00","11:16:00","mav_1:005323038_0",6
"20261207_09:00_mav_1:36166460","11:24:00","11:25:00","mav_1:005321028_0",7
"20261207_09:00_mav_1:36166460","11:43:00","11:44:00","mav_1:005321157_0",8
"20261207_09:00_mav_1:36166460","11:57:00","12:30:00","mav_1:005321236_0",9
"20261207_09:00_mav_1:36166460","12:39:00","12:40:00","mav_1:005321286_0",10
"20261207_09:00_mav_1:36166460","12:57:00","12:58:00","mav_1:005321406_0",11
"20261207_09:00_mav_1:36166460","13:51:00","13:55:00","mav_1:005321559_0",12
"20261207_09:00_mav_1:36166460","14:28:00","14:29:00","mav_1:005321705_0",13
"20261207_09:00_mav_1:36166460","14:53:00","15:01:00","mav_1:005321834_0",14
"20261207_09:00_mav_1:36166460","15:14:00","15:16:00","mav_1:005321925_0",15
"20261207_09:00_mav_1:36166460","15:26:00","15:54:00","mav_1:005518069_0",16
"20261207_09:00_mav_1:36166460","16:04:00","16:05:00","mav_1:005518051_0",17
"20261207_09:00_mav_1:36166460","16:16:00","16:20:00","mav_1:005518036_0",18
"20261207_09:00_mav_1:36166460","16:27:00","16:28:00","mav_1:005517897_0",19
"20261207_09:00_mav_1:36166460","16:33:00","16:34:00","mav_1:005517889_0",20
"20261207_09:00_mav_1:36166460","16:46:00","16:47:00","mav_1:005517863_0",21
"20261207_09:00_mav_1:36166460","16:59:00","17:00:00","mav_1:005517848_0",22
"20261207_09:00_mav_1:36166460","17:08:00","17:08:00","mav_1:005517822_0",23
"20261207_09:00_mav_1:36166460","17:28:00","17:29:00","mav_1:005513748_0",24
"20261207_09:00_mav_1:36166460","18:50:00",,"mav_1:005510017_0",25
)__");
}

TEST(loader, merge_inter_src_rail_prefix) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};

  tt.date_range_ = {2026_y / December / 7, 2026_y / December / 8};
  register_special_stations(tt, ctx);

  load_timetable({}, source_idx_t{0}, ro_railway_files(), tt, ctx);
  load_timetable({}, source_idx_t{1}, mav_files(), tt, ctx);

  auto opts = vector_map<source_idx_t, src_merge_options_t>{
      src_merge_options_t{.merge_subsections = true},
      src_merge_options_t{.merge_subsections = false}};

  finalize(tt, ctx, finalize_options{.src_merge_options_ = opts});

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "20261207_10:00_rorailwaygtfs_2025-74";
  auto const ro_run =
      rt::gtfsrt_resolve_run(date::sys_days{2026_y / December / 7}, tt, nullptr,
                             source_idx_t{0}, td)
          .first;
  ASSERT_TRUE(ro_run.valid());

  *td.mutable_trip_id() = "20261207_09:00_mav_1:36166460";
  auto const mav_run =
      rt::gtfsrt_resolve_run(date::sys_days{2026_y / December / 7}, tt, nullptr,
                             source_idx_t{1}, td)
          .first;
  ASSERT_TRUE(mav_run.valid());

  EXPECT_EQ(ro_run.t_.t_idx_, mav_run.t_.t_idx_);
  EXPECT_EQ(ro_run.stop_range_,
            (interval<stop_idx_t>{stop_idx_t{0U}, stop_idx_t{16U}}));
  EXPECT_EQ(mav_run.stop_range_,
            (interval<stop_idx_t>{stop_idx_t{0U}, stop_idx_t{25U}}));
}

mem_dir zpcg_files() {
  return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone,agency_lang,agency_phone,agency_fare_url,agency_email
zpcg,Željeznički prevoz Crne Gore,https://zpcg.me,Europe/Podgorica,cnr,+382 20 441 197,https://zpcg.me/en/lokalni-prevoz/prodajna-mjesta,info@zpcg.me

# calendar_dates.txt
service_id,date,exception_type
svc_20261208,20261208,1

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_desc,route_type,route_url,route_color,route_text_color
95,zpcg,,Bar - Beograd Centar,,105,,d82234,f6f6f6

# trips.txt
route_id,service_id,trip_id,trip_headsign,trip_short_name,direction_id,block_id
95,svc_20261208,236,Beograd Centar,432,,

# stops.txt
stop_id,stop_code,stop_name,stop_desc,stop_lat,stop_lon,zone_id,stop_url,location_type,parent_station,stop_timezone,wheelchair_boarding,platform_code,level_id
1,,Bar,,42.087261,19.10549,,,0,,,0,,
15,,Kolašin,,42.819553,19.53735,,,0,,,0,,
18,,Mojkovac,,42.952843,19.586367,,,0,,,0,,
22,,Bijelo Polje,,43.054348,19.769432,,,0,,,0,,
23,,Spuž,,42.513458,19.201571,,,0,,,0,,
24,,Danilovgrad,,42.559383,19.113745,,,0,,,0,,
25,,Nikšić,,42.770466,18.944532,,,0,,,0,,
26,,Prijepolje,,43.392849,19.640026,,,0,,,0,,
27,,Priboj,,43.58189,19.524929,,,0,,,0,,
28,,Užice,,43.853447,19.839695,,,0,,,0,,
29,,Požega,,43.840408,20.028872,,,0,,,0,,
3,,Sutomore,,42.139725,19.050251,,,0,,,0,,
30,,Valjevo,,44.270599,19.907227,,,0,,,0,,
31,,Beograd Centar,,44.793629,20.453129,,,0,,,0,,
35,,Pričelje,,42.503899,19.223166,,,0,,,0,,
36,,Ljutotuk,,42.550415,19.158199,,,0,,,0,,
37,,Slap,,42.604195,19.088812,,,0,,,0,,
38,,Bare Šumanovića,,42.619312,19.07802,,,0,,,0,,
39,,Šobajići,,42.632301,19.061556,,,0,,,0,,
40,,Ostrog,,42.653927,19.030651,,,0,,,0,,
41,,Dabovići,,42.675941,19.017076,,,0,,,0,,
42,,Stubica,,42.704201,18.971094,,,0,,,0,,
43,,Crmnica,,42.210812,19.07502,,,0,,,0,,
44,,Vranjina,,42.278465,19.129259,,,0,,,0,,
45,,Morača,,42.315563,19.206709,,,0,,,0,,
46,,Bioče,,42.527794,19.367311,,,0,,,0,,
47,,Kruševački Potok,,42.663521,19.413712,,,0,,,0,,
48,,Kos,,42.742294,19.496241,,,0,,,0,,
49,,Padež,,42.793514,19.548443,,,0,,,0,,
50,,Trebaljevo,,42.888294,19.542156,,,0,,,0,,
51,,Žari,,42.985008,19.617933,,,0,,,0,,
52,,Slijepač Most,,42.989681,19.685928,,,0,,,0,,
53,,Ravna Rijeka,,42.987011,19.710154,,,0,,,0,,
55,,Prijepolje teretna,,43.366436,19.633482,,,0,,,0,,
6,,Golubovci,,42.343647,19.218266,,,0,,,0,,
61,,Rakovica,,44.746651,20.442955,,,0,,,0,,
62,,Kosjerić,,44.000431,19.91889,,,0,,,0,,
65,,Lazarevac,,44.384876,20.245434,,,0,,,0,,
66,,Lajkovac,,44.36787,20.164234,,,0,,,0,,
8,,Podgorica,,42.432007,19.269415,,,0,,,0,,

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence,stop_headsign,pickup_type,drop_off_type,shape_dist_traveled,timepoint,continuous_pickup,continuous_drop_off
236,20:10:43,20:10:43,1,10,,0,0,0.0,1,,
236,20:24:43,20:29:43,3,20,,0,0,8713.416,1,,
236,20:57:43,20:58:43,6,30,,0,0,39074.52,1,,
236,21:09:43,21:20:43,8,40,,0,0,49806.547,1,,
236,22:36:43,22:37:43,15,50,,0,0,114325.5,1,,
236,22:54:43,22:55:43,18,60,,0,0,133705.406,1,,
236,23:20:43,24:10:43,22,70,,0,0,158081.859,1,,
236,25:00:43,25:02:43,55,80,,0,0,199192.859,1,,
236,25:07:43,25:08:43,26,90,,0,0,202442.047,1,,
236,26:07:43,26:08:43,27,100,,0,0,229776.563,1,,
236,27:54:43,28:04:43,28,110,,0,0,291307.688,1,,
236,28:25:43,28:26:43,29,120,,0,0,314179.125,1,,
236,28:54:43,28:55:43,62,130,,0,0,336159.25,1,,
236,29:50:43,29:51:43,30,140,,0,0,377328.125,1,,
236,30:11:43,30:12:43,66,150,,0,0,402446.656,1,,
236,30:18:43,30:19:43,65,160,,0,0,409653.625,1,,
236,30:59:43,31:00:43,61,170,,0,0,460565.625,1,,
236,31:08:43,31:18:43,31,180,,0,0,466401.656,1,,)__");
}

mem_dir srbijavoz_files() {
  return mem_dir::read(R"__(
# agency.txt
agency_id,agency_name,agency_url,agency_timezone,agency_lang
EFZ:72____:,Srbija Voz,https://srbijavoz.rs,Europe/Belgrade,sr

# stops.txt
stop_id,stop_name,stop_lat,stop_lon,location_type,parent_station,stop_timezone
7200251,Земун,44.836710,20.371800,0,,Europe/Belgrade
7200080,Београд центар,44.793630,20.453129,0,,Europe/Belgrade
7200213,Раковица,44.746650,20.442955,0,,Europe/Belgrade
7200111,Лазаревац,44.384890,20.245419,0,,Europe/Belgrade
7200110,Лајковац,44.367870,20.164234,0,,Europe/Belgrade
7200014,Ваљево,44.270600,19.907227,0,,Europe/Belgrade
7200107,Косјерић,44.000430,19.918890,0,,Europe/Belgrade
7200233,Пожега,43.840410,20.028872,0,,Europe/Belgrade
7200208,Ужице,43.853447,19.839695,0,,Europe/Belgrade
7200049,Прибој,43.581890,19.524930,0,,Europe/Belgrade
7200050,Пријепоље,43.392850,19.640026,0,,Europe/Belgrade
7200546,Пријепоље теретна,43.366436,19.633482,0,,Europe/Belgrade
6231302,Bijelo Polje,43.054348,19.769432,0,,Europe/Belgrade
6231305,Mojkovac,42.952843,19.586367,0,,Europe/Belgrade
6231307,Kolašin,42.819553,19.537350,0,,Europe/Belgrade
6231001,Podgorica,42.432007,19.269415,0,,Europe/Belgrade
6231002,Golubovci,42.343647,19.218266,0,,Europe/Belgrade
6294147,Sutomore,42.139725,19.050251,0,,Europe/Belgrade
6231080,Bar,42.087260,19.105490,0,,Europe/Belgrade

# routes.txt
route_id,agency_id,route_short_name,route_long_name,route_type
dtVAUoHsyzNCHRrjVzMvKQ,EFZ:72____:,B 433,,2

# trips.txt
route_id,service_id,trip_id,trip_headsign,direction_id,bikes_allowed,wheelchair_accessible
dtVAUoHsyzNCHRrjVzMvKQ,svc_20261208,dtVAUoHsyzNCHRrjVzMvKQ,Bar,0,2,2

# stop_times.txt
trip_id,arrival_time,departure_time,stop_id,stop_sequence,pickup_type,drop_off_type
dtVAUoHsyzNCHRrjVzMvKQ,20:10:00,20:10:00,6231080,10
dtVAUoHsyzNCHRrjVzMvKQ,20:24:00,20:29:00,6294147,20
dtVAUoHsyzNCHRrjVzMvKQ,20:57:00,20:58:00,6231002,30
dtVAUoHsyzNCHRrjVzMvKQ,21:09:00,21:20:00,6231001,40
dtVAUoHsyzNCHRrjVzMvKQ,22:36:00,22:37:00,6231307,50
dtVAUoHsyzNCHRrjVzMvKQ,22:54:00,22:55:00,6231305,60
dtVAUoHsyzNCHRrjVzMvKQ,23:20:00,24:10:00,6231302,70
dtVAUoHsyzNCHRrjVzMvKQ,25:00:00,25:02:00,7200546,80
dtVAUoHsyzNCHRrjVzMvKQ,25:07:00,25:08:00,7200050,90
dtVAUoHsyzNCHRrjVzMvKQ,26:07:00,26:08:00,7200049,100
dtVAUoHsyzNCHRrjVzMvKQ,27:54:00,28:04:00,7200208,110
dtVAUoHsyzNCHRrjVzMvKQ,28:25:00,28:26:00,7200233,120
dtVAUoHsyzNCHRrjVzMvKQ,28:54:00,28:55:00,7200107,130
dtVAUoHsyzNCHRrjVzMvKQ,29:50:00,29:51:00,7200014,140
dtVAUoHsyzNCHRrjVzMvKQ,30:11:00,30:12:00,7200110,150
dtVAUoHsyzNCHRrjVzMvKQ,30:18:00,30:19:00,7200111,160
dtVAUoHsyzNCHRrjVzMvKQ,30:59:00,31:00:00,7200213,170
dtVAUoHsyzNCHRrjVzMvKQ,31:08:00,31:18:00,7200080,180
dtVAUoHsyzNCHRrjVzMvKQ,31:25:00,31:25:00,7200251,190

# calendar_dates.txt
service_id,date,exception_type
svc_20261208,20261208,1

# feed_info.txt
feed_publisher_name,feed_publisher_url,feed_lang,feed_start_date,feed_end_date
Srbija Voz,https://srbijavoz.rs,sr,20261208,20261208
)__");
}

TEST(loader, merge_inter_src_rail_subsection) {
  auto tt = timetable{};
  auto ctx = loader::import_context{tt};

  tt.date_range_ = {2026_y / December / 7, 2026_y / December / 9};
  register_special_stations(tt, ctx);

  load_timetable({}, source_idx_t{0}, zpcg_files(), tt, ctx);
  load_timetable({}, source_idx_t{1}, srbijavoz_files(), tt, ctx);

  auto opts = vector_map<source_idx_t, src_merge_options_t>{
      src_merge_options_t{.merge_subsections = true},
      src_merge_options_t{.merge_subsections = true}};

  finalize(tt, ctx, finalize_options{.src_merge_options_ = opts});

  auto td = transit_realtime::TripDescriptor();

  *td.mutable_trip_id() = "236";
  auto const zpcg_run =
      rt::gtfsrt_resolve_run(date::sys_days{2026_y / December / 8}, tt, nullptr,
                             source_idx_t{0}, td)
          .first;

  *td.mutable_trip_id() = "dtVAUoHsyzNCHRrjVzMvKQ";
  auto const srbijavoz_run =
      rt::gtfsrt_resolve_run(date::sys_days{2026_y / December / 8}, tt, nullptr,
                             source_idx_t{1}, td)
          .first;

  ASSERT_TRUE(zpcg_run.valid());
  ASSERT_TRUE(srbijavoz_run.valid());

  EXPECT_EQ(zpcg_run.t_.t_idx_, srbijavoz_run.t_.t_idx_);

  EXPECT_EQ(srbijavoz_run.stop_range_,
            (interval<stop_idx_t>{stop_idx_t{0U}, stop_idx_t{19U}}));
}
