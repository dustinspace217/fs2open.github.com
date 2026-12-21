#include "util/FSTestFixture.h"

#include <gtest/gtest.h>
#include <libs/ffmpeg/FFmpeg.h>
#include <sound/ffmpeg/FFmpegWaveFile.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

class FFmpegSeekTest : public test::FSTestFixture {
  public:
	FFmpegSeekTest() : test::FSTestFixture(INIT_CFILE)
	{
		pushModDir("sound");
		pushModDir("seek");
	}

  protected:
	void SetUp() override
	{
		test::FSTestFixture::SetUp();
		libs::ffmpeg::initialize();
	}

	static SCP_vector<uint8_t> read(sound::ffmpeg::FFmpegWaveFile& file, size_t max_bytes)
	{
		SCP_vector<uint8_t> out;
		uint8_t buffer[4096];
		for (int i = 0; i < 10000 && out.size() < max_bytes; ++i) {
			const int got = file.Read(buffer, sizeof(buffer));
			if (got < 0) {
				break;
			}
			out.insert(out.end(), buffer, buffer + got);
		}
		if (out.size() > max_bytes) {
			out.resize(max_bytes);
		}
		return out;
	}

	static void expectSeekMatchesStraightRead(const char* filename)
	{
		sound::ffmpeg::FFmpegWaveFile straight;
		ASSERT_TRUE(straight.Open(filename));
		const auto props = straight.getFileProperties();
		const auto frame = static_cast<size_t>(props.bytes_per_sample * props.num_channels);
		const auto all = read(straight, SIZE_MAX);
		ASSERT_GT(all.size(), frame * props.sample_rate);

		sound::ffmpeg::FFmpegWaveFile sought;
		ASSERT_TRUE(sought.Open(filename));
		// forward, to a time that is not on a packet boundary, then backward
		for (const double target : {1.25, 0.5137, 0.0}) {
			SCOPED_TRACE(target);
			ASSERT_TRUE(sought.Seek(target));
			const auto offset = static_cast<size_t>(target * props.sample_rate) * frame;
			ASSERT_LT(offset, all.size());
			const auto got = read(sought, 8192);
			ASSERT_EQ(got.size(), std::min<size_t>(8192, all.size() - offset));
			{
				// CI TEST ONLY: where and how the sought samples differ from the straight read
				size_t first = got.size();
				int maxdiff = 0;
				for (size_t b = 0; b + 1 < got.size(); b += 2) {
					const int a = static_cast<int16_t>(got[b] | (got[b + 1] << 8));
					const int c = static_cast<int16_t>(all[offset + b] | (all[offset + b + 1] << 8));
					if (a != c && first == got.size()) first = b;
					maxdiff = std::max(maxdiff, std::abs(a - c));
				}
				int shift = -1;
				for (int sft = -4096; sft <= 4096 && shift < 0; sft += static_cast<int>(frame)) {
					if (static_cast<long>(offset) + sft < 0 || offset + sft + got.size() > all.size()) continue;
					if (std::equal(got.begin(), got.end(), all.begin() + offset + sft)) shift = sft + 100000;
				}
				printf("SEEKDIAG %s target %.4f bytes %zu first-diff-byte %zu max-sample-diff %d exact-match-at-shift %d\n", filename, target, got.size(), first, maxdiff, shift < 0 ? -1 : shift - 100000);
			}
			EXPECT_TRUE(std::equal(got.begin(), got.end(), all.begin() + offset));
		}
	}
};

TEST_F(FFmpegSeekTest, wav_seek_reads_the_same_samples_as_a_straight_read)
{
	expectSeekMatchesStraightRead("seek.wav");
}

// decoding alone, so a failure here is not mistaken for one in seeking
TEST_F(FFmpegSeekTest, ogg_reads_the_whole_file)
{
	sound::ffmpeg::FFmpegWaveFile file;
	ASSERT_TRUE(file.Open("seek.ogg"));
	const auto props = file.getFileProperties();
	const auto frame = static_cast<size_t>(props.bytes_per_sample * props.num_channels);
	EXPECT_GT(read(file, SIZE_MAX).size(), frame * props.sample_rate);
}

TEST_F(FFmpegSeekTest, ogg_seek_reads_the_same_samples_as_a_straight_read)
{
#if FSO_FFMPEG_OGG_SEEK_DISABLED
	sound::ffmpeg::FFmpegWaveFile file;
	ASSERT_TRUE(file.Open("seek.ogg"));
	EXPECT_FALSE(file.Seek(1.25));
	GTEST_SKIP() << "Ogg seeking is off with the macOS prebuilt FFmpeg 3.4";
#else
	expectSeekMatchesStraightRead("seek.ogg");
#endif
}
