#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>
#include <exception>
#include <string>
#include <stdexcept>
#include <djinterop/engine/engine.hpp>
#include <djinterop/track.hpp>
#include "djinterop/engine/v3/engine_library.hpp"
#include "djinterop/track_snapshot.hpp"
#include <taglib/fileref.h>
#include <chrono>

namespace fs = std::filesystem;
namespace engine = djinterop::engine;

std::vector<std::string> extentions { ".wav", ".flac", ".mp3" };

bool is_supported_extension(
	const std::string_view s,
	const std::vector<std::string>& exts) {
	for (const auto& ext : exts) {
		if (s == ext) {
			return true;
		}
	}
	return false;
}

bool copy_track(
	const fs::path& source,
	const fs::path& destination,
	const std::uintmax_t source_file_size) {
	fs::create_directories(destination.parent_path()); // idempotent function
	if (fs::exists(destination) && fs::file_size(destination) != source_file_size) {
		std::cerr << "Destination file " << destination << " exists "
			"but its doesn't match the source file\n"; 
		return false;
	}
	return fs::copy_file(source, destination, fs::copy_options::skip_existing);
}

bool is_subdir(
	const fs::path& source,
	const fs::path& destination) {
	// fs::absolute convert paths even NON-EXISTING into absolute
	// e.g. $HOME/./crate -> $HOME/crate
	// fs::canonical converts EXISTING paths and SYMLINKs into absolute paths
	// fs::weakly_canonical convert even NON-EXISTING paths and SYMLINKs into absolute paths
	// we combine them because gcc complains when weakly_canonical converts
	// a relative path whose first element is non-existent
	const auto src = fs::weakly_canonical(fs::absolute(source));
	const auto dst = fs::weakly_canonical(fs::absolute(destination));
	const auto relative_path = dst.lexically_relative(src);
	// std::cout << "src: " << src << "\ndst: " << dst << "\n";
	// std::cout << relative_path << "\n";
	if (relative_path.empty()) {
		throw std::invalid_argument { "The source to destination "
			"relative path cannot be constructed" };
	}
	return !(*relative_path.begin() == "..");
}

bool is_valid_track(const TagLib::FileRef&  fileref) {
	if (fileref.isNull()) return false;
	if (!fileref.file()->isValid()) return false;
	if (fileref.audioProperties() == nullptr) return false;
	const auto props = fileref.audioProperties();
	if (!props->channels()) return false;
	if (!props->sampleRate()) return false;
	if (!props->lengthInMilliseconds()) return false;
	return true;
}

std::optional<djinterop::track_snapshot> create_track_snapshot(const TagLib::FileRef& fileref) {
	djinterop::track_snapshot ts{};
	if (fileref.isNull()) {
		return std::nullopt;
	}
	const auto tag = fileref.tag();
	if (tag != nullptr) {
		if (!tag->title().isEmpty()) {
			ts.title = tag->title().to8Bit(true);
		}
		if (!tag->artist().isEmpty()) {
			ts.artist = tag->artist().to8Bit(true);
		}
		if (!tag->album().isEmpty()) {
			ts.album = tag->album().to8Bit(true);
		}
		if (!tag->genre().isEmpty()) {
			ts.genre = tag->genre().to8Bit(true);
		}
		if (tag->year()) {
			ts.year = tag->year();
		}
	}
	const auto props = fileref.audioProperties();
	if (props != nullptr) {
		if (props->lengthInMilliseconds()) {
			ts.duration = std::chrono::milliseconds { props->lengthInMilliseconds() };
		}
		if (props->sampleRate()) {
			ts.sample_rate = props->sampleRate();
		}
		if (props->bitrate()) {
			ts.bitrate = props->bitrate();
		}
	}
	return ts;
}

int run(int argc, char* argv[]) {
	// std::cout << "Hello, Engine DJ!\n";

	if (argc != 4) {
		std::cerr << "wrong number of args: engine-cli import <playlist folder> <destination folder>\n";
		return 1;
	}

	// curly braces means list-initialization
	// there are 4 ways to initialize a variable in modern C++
	// a practical approach is to reserve curly braces for object initialization
	// and parentheses for function calling
	if (std::string_view { argv[1] } != "import") {
		std::cerr << "the first argument must be 'import'\n";
		return 1;
	}

	// type  name  initializer
	fs::path src { argv[2] };
	fs::path dst { argv[3] };

	if (!fs::is_directory(src)) {
		std::cerr << "the <playlist folder> must be a directory\n";
		return 1;
	}
	if (is_subdir(src, dst)) {
		std::cerr << "the <destination folder> must not in a subfolder of <playlist folder>\n";
		return 1;
	}
	if (is_subdir(dst, src)) {
		std::cerr << "the <playlist folder> must not in a subfolder of <destination folder>\n";
		return 1;
	}

	fs::path dbpath { dst / "Engine Library" };

	fs::create_directories(dbpath); // idempotent function

	// initialize primitive types with curly braces to their default values
	// it avoids invoking undefined behavior
	bool db_created{};
	auto db = engine::create_or_load_database(dbpath, engine::latest_schema, db_created);
	const auto engine = djinterop::engine::v3::engine_library::load(dbpath);
	auto track_table = engine.track();
	if (db_created) {
		std::cout << "the engine dj database was created" << "\n";
	} else {
		std::cout << "the engine dj database was loaded" << "\n";
	}

	for (const auto& entry : fs::recursive_directory_iterator{src}) {
		if (entry.is_symlink() || ! entry.is_regular_file()) {
			continue;
		}
		if (!is_supported_extension(entry.path().extension().string(), extentions)) {
			continue;
		}
		const auto dest_path = dst / "Music" / fs::relative(entry, src);
		const auto rel_path = dest_path.lexically_relative(dbpath);
		if (!db.tracks_by_relative_path(rel_path).empty()) {
			std::cout << "[SKIP] " << rel_path << "\n";
			continue;
		}
		const auto file_size = fs::file_size(entry);
		TagLib::FileRef fileref { entry.path().c_str() };
		if (!file_size || !is_valid_track(fileref)) {
			std::cout << "[SKIP] [NO VALUE] " << rel_path << "\n";
			continue;
		}

		auto ts = create_track_snapshot(fileref);
		if (!ts.has_value()) continue;

		if (copy_track(entry, dest_path, file_size)) {
			std::cout << "[COPIED] " << rel_path << "\n";
		} else {
			std::cout << "[EXISTS] " << rel_path << "\n";
		}

		ts->file_bytes = file_size;
		ts->relative_path = rel_path.string();
		const auto track = db.create_track(*ts);
		std::cout << "[INSERTED] #" << track.id() << " " << rel_path << "\n";
		track_table.set_is_analyzed(track.id(), false);
		// std::cout << "is analyzed? " << track_table.get_is_analyzed(track.id()) << "\n";
		// std::cout << ts.value() << "\n";
	}
	return 0;
}

int main(int argc, char* argv[]) {
	try {
		// fs::path source { "./sample/crate" };
		// fs::path dest { "sample/export" };
		// std::cout << is_subdir("sample/crate", "export") << "\n";
		// std::cout << is_subdir("sample/crate", "sample/crate/export") << "\n";
		// std::cout << is_subdir("sample/crate/house", "./sample/crate") << "\n";
		// std::cout << is_subdir("sample/crate", "./sample/crate/export") << "\n";

		// special rule of the main function:
		// returns 0 by default when it arrives at the end
		return run(argc, argv);
	} catch (const std::exception& e) {
		std::cerr << e.what() << "\n";
		return 1;
	}
}
