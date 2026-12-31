// $Id: lasspatialreference_test.cpp 1102 2009-03-16 14:57:12Z hobu $
//
// (C) Copyright Mateusz Loskot 2008, mateusz@loskot.net
// Distributed under the BSD License
// (See accompanying file LICENSE.txt or copy at
// http://www.opensource.org/licenses/bsd-license.php)
//
#include <liblas/liblas.hpp>
#include <tut/tut.hpp>
#include <algorithm>
#include <string>
#include <vector>
#include <stdexcept>
#include "common.hpp"
#include "liblas_test.hpp"

namespace tut
{ 
    struct lasspatialreference_data
    {
        liblas::SpatialReference m_default;
        std::string utm17_filename;
        std::string utm15_filename;

        lasspatialreference_data()
            : utm17_filename(g_test_data_path + "//srs.las")
            , utm15_filename(g_test_data_path + "//1.2_3.las")
        {}
    };

    typedef test_group<lasspatialreference_data> tg;
    typedef tg::object to;

    tg test_group_lasspatialreference("liblas::SpatialReference");


    // Test default constructor
    template<>
    template<>
    void to::test<1>()
    {
        
        ensure_equals(m_default.GetProj4(), "");
        ensure_equals(m_default.GetWKT(), "");
    }
    
#ifdef HAVE_GDAL

    // Test fetching SRS from an existing file
    template<>
    template<>
    void to::test<2>()
    {
        std::ifstream ifs;
        ifs.open(utm17_filename.c_str(), std::ios::in | std::ios::binary);
        liblas::Reader reader(ifs);
        
        liblas::Header const& header = reader.GetHeader();
        liblas::SpatialReference const& ref = header.GetSRS();
        
        const char* wkt_c = "PROJCS[\"WGS 84 / UTM zone 17N\",GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0],UNIT[\"degree\",0.0174532925199433],AUTHORITY[\"EPSG\",\"4326\"]],PROJECTION[\"Transverse_Mercator\"],PARAMETER[\"latitude_of_origin\",0],PARAMETER[\"central_meridian\",-81],PARAMETER[\"scale_factor\",0.9996],PARAMETER[\"false_easting\",500000],PARAMETER[\"false_northing\",0],UNIT[\"metre\",1,AUTHORITY[\"EPSG\",\"9001\"]],AUTHORITY[\"EPSG\",\"32617\"]]";
        ensure_equals("WKT comparison", ref.GetWKT(), wkt_c );
        
        const char* proj4_c = "+proj=utm +zone=17 +datum=WGS84 +units=m +no_defs ";
        ensure_equals("Proj.4 comparison", ref.GetProj4(), proj4_c);

    }

    // Test round-tripping proj.4 string
    template<>
    template<>
    void to::test<3>()
    {
        liblas::SpatialReference ref;
        const char* proj4_c = "+proj=utm +zone=15 +ellps=WGS84 +towgs84=0,0,0,0,0,0,0 +units=m +no_defs ";
        ref.SetProj4(proj4_c);

        liblas::SpatialReference ref2;
        ref2.SetProj4(ref.GetProj4());
        
        // ensure_equals("Proj.4 i/o", ref, ref2);
        
        ensure_equals("Proj.4 comparison", ref.GetProj4(), proj4_c);
        
    }

    // Test setting EPSG:4326 from User string
    template<>
    template<>
    void to::test<4>()
    {
        liblas::SpatialReference ref;
        const char* code = "EPSG:4326";
        const char* proj4_c = "+proj=longlat +datum=WGS84 +no_defs ";
        const char* wkt_c = "GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0,AUTHORITY[\"EPSG\",\"8901\"]],UNIT[\"degree\",0.0174532925199433,AUTHORITY[\"EPSG\",\"9122\"]],AUTHORITY[\"EPSG\",\"4326\"]]";
        ref.SetFromUserInput(code);
        
        ensure_equals("Proj.4 comparison", ref.GetProj4(), proj4_c);
        ensure_equals("WKT comparison", ref.GetWKT(), wkt_c );
        
    }

    // Test reprojecting UTM 15 to DD with a filter
    template<>
    template<>
    void to::test<5>()
    {
        std::ifstream ifs;
        ifs.open(utm15_filename.c_str(), std::ios::in | std::ios::binary);
        liblas::Reader reader(ifs);
        
        liblas::Header const& header = reader.GetHeader();
        liblas::SpatialReference const& in_ref = header.GetSRS();
        
        const char* utm15_wkt = "PROJCS[\"NAD83 / UTM zone 15N\",GEOGCS[\"NAD83\",DATUM[\"North_American_Datum_1983\",SPHEROID[\"GRS 1980\",6378137,298.2572221010002,AUTHORITY[\"EPSG\",\"7019\"]],AUTHORITY[\"EPSG\",\"6269\"]],PRIMEM[\"Greenwich\",0],UNIT[\"degree\",0.0174532925199433],AUTHORITY[\"EPSG\",\"4269\"]],PROJECTION[\"Transverse_Mercator\"],PARAMETER[\"latitude_of_origin\",0],PARAMETER[\"central_meridian\",-93],PARAMETER[\"scale_factor\",0.9996],PARAMETER[\"false_easting\",500000],PARAMETER[\"false_northing\",0],UNIT[\"metre\",1,AUTHORITY[\"EPSG\",\"9001\"]],AUTHORITY[\"EPSG\",\"26915\"]]";
        ensure_equals("Input WKT comparison", in_ref.GetWKT(), utm15_wkt);

        const char* epsg4326_wkt = "GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0],UNIT[\"degree\",0.0174532925199433],AUTHORITY[\"EPSG\",\"4326\"]]";
        
        liblas::SpatialReference out_ref;
        out_ref.SetWKT(epsg4326_wkt);
        liblas::SpatialReference test_ref;
        test_ref.SetWKT(out_ref.GetWKT());
        
        ensure_equals("Output WKT comparison", out_ref, test_ref);
        
        liblas::Header out_hdr(header);
        out_hdr.SetScale(0.00000001, 0.00000001, 0.01);
        out_hdr.SetOffset(0,0,0);
        liblas::TransformPtr srs_transform = liblas::TransformPtr(new liblas::ReprojectionTransform(in_ref, out_ref, &out_hdr));
        
        std::vector<liblas::TransformPtr> transforms;
        transforms.push_back(srs_transform);
        reader.ReadPointAt(0);

        liblas::Point unprojected_point = reader.GetPoint();
        
        ensure_distance("unprojected_point.GetX()", 
                        unprojected_point.GetX(), 
                        double(470692.44), 
                        0.01);

        ensure_distance("unprojected_point.GetY()", 
                        unprojected_point.GetY(), 
                        double(4602888.90), 
                        0.01);
                        
        reader.SetTransforms(transforms);

        // This should throw an out of range exception because the given scale/offset 
        // combination is not sufficient to store the data.
        try
        {
            reader.ReadPointAt(0);
            ensure("std::domain_error was not thrown", false);
        }
        catch (std::domain_error const& e)
        {
            ensure(e.what(), true);
        }
        
        liblas::Header out_hdr2(header);
        
        out_hdr2.SetScale(0.0000001, 0.0000001, 0.01);
        out_hdr2.SetOffset(0,0,0);

        srs_transform = liblas::TransformPtr(new liblas::ReprojectionTransform(in_ref, out_ref, &out_hdr2));
        
        transforms.clear();
        transforms.push_back(srs_transform);
        reader.SetTransforms(transforms);
        
        reader.Reset();
        reader.ReadPointAt(0);

        
        liblas::Point const& projected_point = reader.GetPoint();

        ensure_distance("projected_point.GetX()", 
                        projected_point.GetX(), 
                        double(-93.35156259), 
                        0.0000001);
        ensure_distance("projected_point.GetY()", 
                        projected_point.GetY(), 
                        double(41.57714839), 
                        0.000001);
        
    }

    // Test VLR sizes from setting SRS
    template<>
    template<>
    void to::test<6>()
    {
        liblas::SpatialReference ref;
        const char* code = "EPSG:4326";
        ref.SetFromUserInput(code);
        
        std::vector<liblas::VariableRecord> const& vlrs = ref.GetVLRs();
        ensure_equals("VLR count", vlrs.size(), boost::uint32_t(4));
        ensure_equals("First record size", vlrs[0].GetRecordLength(), boost::uint32_t(64));
        
    }

    // Test incorporation of vertical datum information into WKT string and
    // into GeoTIFF VLRs. 
    template<>
    template<>
    void to::test<7>()
    {
        liblas::SpatialReference ref;
        const char* wkt_c = "COMPD_CS[\"WGS 84 + VERT_CS\",GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0,AUTHORITY[\"EPSG\",\"8901\"]],UNIT[\"degree\",0.0174532925199433,AUTHORITY[\"EPSG\",\"9122\"]],AUTHORITY[\"EPSG\",\"4326\"]],VERT_CS[\"NAVD88 height\",VERT_DATUM[\"North American Vertical Datum 1988\",2005,AUTHORITY[\"EPSG\",\"5103\"],EXTENSION[\"PROJ4_GRIDS\",\"g2003conus.gtx\"]],UNIT[\"metre\",1,AUTHORITY[\"EPSG\",\"9001\"]],AXIS[\"Up\",UP],AUTHORITY[\"EPSG\",\"5703\"]]]";
        const char* exp_gtiff = "Geotiff_Information:\n   Version: 1\n   Key_Revision: 1.0\n   Tagged_Information:\n      End_Of_Tags.\n   Keyed_Information:\n      GTRasterTypeGeoKey (Short,1): RasterPixelIsArea\n      GTModelTypeGeoKey (Short,1): ModelTypeGeographic\n      GeogAngularUnitsGeoKey (Short,1): Angular_Degree\n      GeogCitationGeoKey (Ascii,7): \"WGS 84\"\n      GeographicTypeGeoKey (Short,1): GCS_WGS_84\n      GeogInvFlatteningGeoKey (Double,1): 298.257223563    \n      GeogSemiMajorAxisGeoKey (Double,1): 6378137          \n      VerticalCitationGeoKey (Ascii,14): \"NAVD88 height\"\n      VerticalCSTypeGeoKey (Short,1): Unknown-5703\n      VerticalDatumGeoKey (Short,1): Unknown-5103\n      VerticalUnitsGeoKey (Short,1): Linear_Meter\n      End_Of_Keys.\n   End_Of_Geotiff.\n";

        ref.SetFromUserInput(wkt_c);
        
        liblas::SpatialReference test_ref;
        test_ref.SetWKT(ref.GetWKT(liblas::SpatialReference::eCompoundOK));
        ensure_equals("WKT comparison", ref, test_ref );
        
        std::vector<liblas::VariableRecord> const& vlrs = ref.GetVLRs();
        ensure_equals("VLR count", vlrs.size(), boost::uint32_t(4));
        ensure_equals("First record size", vlrs[0].GetRecordLength(), boost::uint32_t(96));

        liblas::property_tree::ptree tree = ref.GetPTree();
        std::string gtiff = tree.get<std::string>("gtiff");

        ensure_equals("GeoTIFF Tags", gtiff, exp_gtiff );

        // Now try stripping away the WKT VLR and see that we get the GeoTIFF 
        // derived version instead.
        ref.ClearVLRs( liblas::SpatialReference::eOGRWKT );

        wkt_c = "COMPD_CS[\"unknown\",GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0],UNIT[\"degree\",0.0174532925199433],AUTHORITY[\"EPSG\",\"4326\"]],VERT_CS[\"NAVD88 height\",VERT_DATUM[\"North American Vertical Datum 1988\",2005,AUTHORITY[\"EPSG\",\"5103\"],EXTENSION[\"PROJ4_GRIDS\",\"g2003conus.gtx,g2003alaska.gtx,g2003h01.gtx,g2003p01.gtx\"]],UNIT[\"metre\",1,AUTHORITY[\"EPSG\",\"9001\"]],AXIS[\"Up\",UP],AUTHORITY[\"EPSG\",\"5703\"]]]";
        // ensure_equals("non OGR WKT comparison", ref.GetWKT(liblas::SpatialReference::eCompoundOK), wkt_c );
        
        liblas::SpatialReference ref2;
        ref2.SetWKT(wkt_c);
        
        liblas::SpatialReference test_ref2;
        test_ref2.SetWKT(ref2.GetWKT(liblas::SpatialReference::eCompoundOK));
        ensure_equals("WKT comparison from geotiff", ref2, test_ref2 );

    }

    // Try writing a compound coordinate system to file and ensure we get back
    // WKT with the geoidgrids (from the WKT VLR).
    template<>
    template<>
    void to::test<8>()
    {
        std::string tmpfile_(g_test_data_path + "//tmp_srs.las");
        liblas::SpatialReference ref, result_ref;
        const char* wkt_c = "COMPD_CS[\"WGS 84 + VERT_CS\",GEOGCS[\"WGS 84\",DATUM[\"WGS_1984\",SPHEROID[\"WGS 84\",6378137,298.257223563,AUTHORITY[\"EPSG\",\"7030\"]],AUTHORITY[\"EPSG\",\"6326\"]],PRIMEM[\"Greenwich\",0,AUTHORITY[\"EPSG\",\"8901\"]],UNIT[\"degree\",0.0174532925199433,AUTHORITY[\"EPSG\",\"9122\"]],AUTHORITY[\"EPSG\",\"4326\"]],VERT_CS[\"NAVD88 height\",VERT_DATUM[\"North American Vertical Datum 1988\",2005,AUTHORITY[\"EPSG\",\"5103\"],EXTENSION[\"PROJ4_GRIDS\",\"g2003conus.gtx,g2003alaska.gtx,g2003h01.gtx,g2003p01.gtx\"]],UNIT[\"metre\",1,AUTHORITY[\"EPSG\",\"9001\"]],AXIS[\"Up\",UP],AUTHORITY[\"EPSG\",\"5703\"]]]";

        ref.SetFromUserInput( wkt_c );

        // Write a very simple file with our SRS and one point.
        {
            std::ofstream ofs;
            ofs.open(tmpfile_.c_str(), std::ios::out | std::ios::binary);

            liblas::Header header;
            header.SetSRS( ref );

            liblas::Writer writer(ofs, header);
            
            liblas::Point point(&writer.GetHeader());
            point.SetCoordinates( -117, 33, 100 );
            writer.WritePoint( point );
        }

        // Reopen and check contents. 
        {
            std::ifstream ifs;
            ifs.open( tmpfile_.c_str(), std::ios::in | std::ios::binary );
            
            liblas::Reader reader(ifs);

            liblas::Header const& header = reader.GetHeader();
            
            result_ref = header.GetSRS();
        }

        ensure_equals("WKT comparison", ref.GetWKT(liblas::SpatialReference::eCompoundOK), wkt_c );

        // Cleanup 
        std::remove(tmpfile_.c_str());
    }

    // Try writing only the WKT VLR to a file, and see if the resulting
    // file still works ok.
    template<>
    template<>
    void to::test<9>()
    {
        std::string tmpfile_(g_test_data_path + "//tmp_srs_9.las");
        liblas::SpatialReference ref, result_ref;

        ref.SetFromUserInput( "EPSG:4326" );
        ref.ClearVLRs( liblas::SpatialReference::eGeoTIFF );

        // Write a very simple file with our SRS and one point.
        {
            std::ofstream ofs;
            ofs.open(tmpfile_.c_str(), std::ios::out | std::ios::binary);

            liblas::Header header;
            header.SetSRS( ref );

            liblas::Writer writer(ofs, header);
            
            liblas::Point point(&writer.GetHeader());
            point.SetCoordinates( -117, 33, 100 );
            writer.WritePoint( point );
        }

        // Reopen and check contents. 
        {
            std::ifstream ifs;
            ifs.open( tmpfile_.c_str(), std::ios::in | std::ios::binary );
            
            liblas::Reader reader(ifs);

            liblas::Header const& header = reader.GetHeader();
            
            result_ref = header.GetSRS();
        }

        std::vector<liblas::VariableRecord> const& vlrs = ref.GetVLRs();
        ensure_equals("VLR count", vlrs.size(), boost::uint32_t(1));

        liblas::property_tree::ptree tree = ref.GetPTree();
        std::string gtiff = tree.get<std::string>("gtiff");

        // there should be no geotiff definition.
        ensure_equals("GeoTIFF Tags", gtiff, "" );

        // Cleanup 
        std::remove(tmpfile_.c_str());
    }

    // GeoTIFF citation strings are copied into fixed-size buffers while the
    // SRS is parsed. Build GeoKeyDirectory and GeoAsciiParams VLRs in memory
    // and ask for the WKT; an over-long citation must not write past the
    // destination buffer.
    namespace
    {
        liblas::VariableRecord make_geovlr(uint16_t id, std::vector<uint8_t> const& data)
        {
            liblas::VariableRecord vlr;
            vlr.SetUserId("LASF_Projection");
            vlr.SetRecordId(id);
            vlr.SetRecordLength(static_cast<uint16_t>(data.size()));
            vlr.SetData(data);
            return vlr;
        }

        void push16(std::vector<uint8_t>& v, uint16_t x)
        {
            v.push_back(static_cast<uint8_t>(x & 0xff));
            v.push_back(static_cast<uint8_t>(x >> 8));
        }

        // citation_key: 3073 (PCSCitationGeoKey) or 1026 (GTCitationGeoKey)
        std::string wkt_for_citation(uint16_t citation_key, std::string const& citation)
        {
            // keys must be sorted by key id
            uint16_t const keys[][4] = {
                { 1024, 0, 1, 1 },      // GTModelTypeGeoKey = ModelTypeProjected
                { 1025, 0, 1, 1 },      // GTRasterTypeGeoKey = PixelIsArea
                { citation_key, 34737, static_cast<uint16_t>(citation.size()), 0 },
                { 3072, 0, 1, 32767 }   // ProjectedCSTypeGeoKey = user-defined
            };
            std::vector<uint8_t> dir;
            push16(dir, 1); push16(dir, 1); push16(dir, 0); push16(dir, 4);
            uint16_t sorted[4][4];
            std::copy(&keys[0][0], &keys[0][0] + 16, &sorted[0][0]);
            for (int i = 0; i < 4; ++i)
                for (int j = i + 1; j < 4; ++j)
                    if (sorted[j][0] < sorted[i][0])
                        for (int k = 0; k < 4; ++k)
                            std::swap(sorted[i][k], sorted[j][k]);
            for (int i = 0; i < 4; ++i)
                for (int k = 0; k < 4; ++k)
                    push16(dir, sorted[i][k]);

            std::vector<uint8_t> ascii(citation.begin(), citation.end());

            std::vector<liblas::VariableRecord> vlrs;
            vlrs.push_back(make_geovlr(34735, dir));
            vlrs.push_back(make_geovlr(34737, ascii));

            liblas::SpatialReference ref;
            ref.SetVLRs(vlrs);
            // GetGTIF() builds the GeoTIFF handle from the VLRs; GetWKT() decodes it
            ref.GetGTIF();
            return ref.GetWKT();
        }
    }

    // UTM citation: datum name longer than the destination buffer
    template<>
    template<>
    void to::test<10>()
    {
        // fits (127 characters): parsed as before
        wkt_for_citation(3073, "UTM Zone 17N|Datum = " + std::string(127, 'A') + "|");
        // does not fit: must be truncated, not written past the buffer
        wkt_for_citation(3073, "UTM Zone 17N|Datum = " + std::string(400, 'A') + "|");
        // no terminating '|' after the datum name
        wkt_for_citation(3073, "UTM Zone 17N|Datum = " + std::string(400, 'A'));
        // no datum, unit name longer than the destination buffer
        wkt_for_citation(3073, "UTM Zone " + std::string(150, 'C'));
        wkt_for_citation(3073, "UTM Zone " + std::string(150, 'C') + "|");
        // a regular citation is still accepted
        wkt_for_citation(3073, "UTM Zone 17N|Datum = NAD83|");
    }

    // State Plane citation: name longer than the destination buffer, and
    // a name that is not newline-terminated
    template<>
    template<>
    void to::test<11>()
    {
        wkt_for_citation(1026, "Projection Name = _StatePlane_" + std::string(100, 'B') + "\n|");
        wkt_for_citation(1026, "Projection Name = _StatePlane_" + std::string(128, 'B') + "\n|");
        wkt_for_citation(1026, "Projection Name = _StatePlane_" + std::string(20, 'B') + "|");
    }

    // Erdas Imagine citation: values longer than the destination buffer
    template<>
    template<>
    void to::test<12>()
    {
        wkt_for_citation(3073, "IMAGINE GeoTIFF Support\n$X\n" + std::string(243, 'A') + "|");
        wkt_for_citation(3073, "IMAGINE GeoTIFF Support\n$X\n" + std::string(400, 'A') + "|");
    }

    // Keys stored with a type other than the one the GeoTIFF specification
    // demands are treated as missing. Otherwise the size of the destination
    // would be counted in elements of the wrong type.
    namespace
    {
        struct geokey { uint16_t id, location, count, value; };

        // keys must be sorted by id
        std::string wkt_for_keys(std::vector<geokey> const& keys, std::size_t doubles, std::string const& ascii)
        {
            std::vector<uint8_t> dir;
            push16(dir, 1); push16(dir, 1); push16(dir, 0); push16(dir, static_cast<uint16_t>(keys.size()));
            for (std::size_t i = 0; i < keys.size(); ++i)
            {
                push16(dir, keys[i].id); push16(dir, keys[i].location);
                push16(dir, keys[i].count); push16(dir, keys[i].value);
            }

            std::vector<liblas::VariableRecord> vlrs;
            vlrs.push_back(make_geovlr(34735, dir));
            if (doubles > 0)
                vlrs.push_back(make_geovlr(34736, std::vector<uint8_t>(doubles * 8, 0x41)));
            if (!ascii.empty())
                vlrs.push_back(make_geovlr(34737, std::vector<uint8_t>(ascii.begin(), ascii.end())));

            liblas::SpatialReference ref;
            ref.SetVLRs(vlrs);
            ref.GetGTIF();
            return ref.GetWKT(liblas::SpatialReference::eCompoundOK);
        }

        // Base directory for a coordinate system without EPSG codes, plus one key
        std::vector<geokey> with_key(uint16_t model, geokey const* extra)
        {
            geokey const base[] = {
                { 1024, 0, 1, model },  // GTModelTypeGeoKey
                { 1025, 0, 1, 1 },      // GTRasterTypeGeoKey = PixelIsArea
                { 2048, 0, 1, 32767 },  // GeographicTypeGeoKey = user-defined
                { 3072, 0, 1, 32767 },  // ProjectedCSTypeGeoKey = user-defined
                { 4096, 0, 1, 5703 }    // VerticalCSTypeGeoKey = NAVD88 height
            };
            std::vector<geokey> keys;
            for (int i = 0; i < 5; ++i)
            {
                if (extra && extra->id < base[i].id) { keys.push_back(*extra); extra = 0; }
                if (extra && extra->id == base[i].id) { keys.push_back(*extra); extra = 0; continue; }
                keys.push_back(base[i]);
            }
            if (extra) keys.push_back(*extra);
            return keys;
        }
    }

    // Citation keys with a type other than ASCII
    template<>
    template<>
    void to::test<13>()
    {
        uint16_t const citations[] = { 1026, 2049, 3073, 4097 };
        uint16_t const models[] = { 1, 2, 3, 32767 };       // projected, geographic, geocentric, user-defined
        for (int m = 0; m < 4; ++m)
        {
            uint16_t const model = models[m];
            std::string const missing = wkt_for_keys(with_key(model, 0), 0, "");
            for (int i = 0; i < 4; ++i)
            {
                geokey const as_double = { citations[i], 34736, 700, 0 };
                ensure_equals("DOUBLE citation is ignored", wkt_for_keys(with_key(model, &as_double), 700, ""), missing);
                geokey const as_short = { citations[i], 0, 1, 0x4141 };
                ensure_equals("SHORT citation is ignored", wkt_for_keys(with_key(model, &as_short), 0, ""), missing);
            }
        }

        // a citation of the right type is still used
        geokey const as_ascii = { 1026, 34737, 9, 0 };
        ensure("ASCII citation is used",
               wkt_for_keys(with_key(1, &as_ascii), 0, "Test site|").find("Test site") != std::string::npos);
    }

    // Numeric keys with the wrong type or too many values
    template<>
    template<>
    void to::test<14>()
    {
        // SHORT expected: ProjLinearUnitsInterpCorrectGeoKey (GDAL), ProjLinearUnitsGeoKey,
        // VerticalDatumGeoKey and VerticalUnitsGeoKey
        uint16_t const shorts[] = { 3059, 3076, 4098, 4099 };
        std::string const missing = wkt_for_keys(with_key(1, 0), 0, "");
        for (int i = 0; i < 4; ++i)
        {
            geokey const as_double = { shorts[i], 34736, 1, 0 };
            ensure_equals("DOUBLE value is ignored", wkt_for_keys(with_key(1, &as_double), 1, ""), missing);
        }

        // VerticalCSTypeGeoKey: the key of the base directory is replaced
        geokey const vertical = { 4096, 34736, 1, 0 };
        std::vector<geokey> no_vertical = with_key(1, 0);
        no_vertical.pop_back();
        ensure_equals("DOUBLE vertical CS is ignored",
                      wkt_for_keys(with_key(1, &vertical), 1, ""), wkt_for_keys(no_vertical, 0, ""));

        // ProjLinearUnitSizeGeoKey: a single DOUBLE, read for an Imagine citation with a linear unit
        std::string const citation = "PCS Name = Test|LUnits = unknown unit|";
        std::vector<geokey> keys = with_key(1, 0);
        geokey const pcs_citation = { 3073, 34737, static_cast<uint16_t>(citation.size()), 0 };
        geokey const unit_size = { 3077, 34736, 8, 0 };
        keys.insert(keys.begin() + 4, unit_size);
        keys.insert(keys.begin() + 4, pcs_citation);
        ensure("SRS is read", !wkt_for_keys(keys, 8, citation).empty());
    }

    // A GeoTIFF key directory shorter than its own header is ignored
    template<>
    template<>
    void to::test<15>()
    {
        for (std::size_t size = 1; size < 8; ++size)
        {
            std::vector<uint8_t> const directory(size, 1);
            std::vector<liblas::VariableRecord> const vlrs(1, make_geovlr(34735, directory));
            liblas::SpatialReference ref(vlrs);
            ensure_equals("no SRS", ref.GetWKT(), "");
        }
    }

#endif

}
