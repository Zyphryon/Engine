// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Zyphryon.Graphic/Material.hpp"
#include "Zyphryon.Math/Geometry/Rect.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    /// \brief Represents a font resource containing glyph metrics, kerning data, and one material per atlas page.
    class ZY_API Font final : public ZyContent::AbstractResource<Font>
    {
    public:

        /// \brief Represents where the layout puts one glyph of a run.
        struct Placement final
        {
            /// The glyph's bounds in font units, offset by the pen and relative to the run's origin.
            Rect   Local;

            /// The glyph's bounds in texture coordinates, within its atlas page.
            Rect   Atlas;

            /// The atlas page the glyph was baked onto, which selects the material to draw it with.
            UInt32 Page;
        };

        /// \brief Represents an individual glyph in the font.
        struct Glyph final
        {
            /// The glyph's bounds in font units, relative to the baseline.
            Rect   Local;

            /// The glyph's bounds in texture coordinates, within its atlas page.
            Rect   Atlas;

            /// The pen's advance along x after drawing the glyph, in font units.
            Real32 Advance;

            /// The atlas page the glyph was baked onto, which selects the material to draw it with.
            UInt32 Page;
        };

        /// \brief Represents the metrics of the font typeface.
        struct Metrics final
        {
            /// The nominal size the glyphs were generated at.
            Real32 Size               = 0.0f;

            /// The spread of the signed distance field.
            Real32 Distance           = 0.0f;

            /// The distance from the baseline to the top of typical ascenders.
            Real32 Ascender           = 0.0f;

            /// The distance from the baseline to the bottom of typical descenders.
            Real32 Descender          = 0.0f;

            /// The extra distance between the descenders of one line and the ascenders of the next.
            Real32 Gap                = 0.0f;

            /// The vertical offset from the baseline to the top of the underline.
            Real32 UnderlineOffset    = 0.0f;

            /// The total vertical space the underline takes.
            Real32 UnderlineSize      = 0.0f;

            /// The visual thickness of the underline stroke.
            Real32 UnderlineThickness = 0.0f;
        };

        /// \brief The glyphs, keyed by codepoint.
        using Glyphs  = Table<UInt32, Glyph>;

        /// \brief The kerning adjustments, keyed by codepoint pair.
        using Kerning = Table<UInt64, Real64>;

        /// \brief The materials, one per atlas page, indexed by `Glyph::Page`.
        using Atlases = Sequence<Retainer<ZyGraphic::Material>>;

    public:

        /// \brief Constructs a font resource with the given content key.
        ///
        /// \param Key The URI key identifying this font resource.
        explicit Font(AnyRef<ZyContent::Uri> Key);

        /// \brief Initializes the font with its metrics, glyphs, kerning pairs and one material per atlas page.
        ///
        /// \param Metrics The size, field spread, ascent, descent, line gap and underline of the face.
        /// \param Glyphs  The table of glyphs indexed by Unicode codepoint.
        /// \param Kerning The table of kerning adjustments for character pairs.
        /// \param Atlases The materials, one per atlas page, indexed by `Glyph::Page`.
        void Setup(AnyRef<Metrics> Metrics, AnyRef<Glyphs> Glyphs, AnyRef<Kerning> Kerning, AnyRef<Atlases> Atlases);

        /// \brief Gets the font metrics describing ascent, descent, and underline properties.
        ///
        /// \return The metrics the font was set up with.
        ZY_INLINE ConstRef<Metrics> GetMetrics() const
        {
            return mMetrics;
        }

        /// \brief Gets the line height for the specified font size.
        ///
        /// \param Size The desired font size in points.
        /// \return The vertical spacing between baselines in pixels.
        ZY_INLINE Real32 GetLineHeight(Real32 Size) const
        {
            return (mMetrics.Ascender - mMetrics.Descender + mMetrics.Gap) * Size;
        }

        /// \brief Gets the glyph data for a specific Unicode codepoint.
        ///
        /// \param Codepoint The Unicode codepoint to look up.
        /// \param Fallback  The codepoint to use if the requested glyph is not available.
        /// \return The glyph data, or `nullptr` if neither the codepoint nor the fallback exists.
        ZY_INLINE ConstPtr<Glyph> GetGlyph(UInt32 Codepoint, UInt32 Fallback = '?') const
        {
            if (const ConstPtr<Glyph> Result = Find(Codepoint))
            {
                return Result;
            }
            return Fallback != 0 && Codepoint != Fallback ? Find(Fallback) : nullptr;
        }

        /// \brief Gets the kerning adjustment between two consecutive glyphs.
        ///
        /// \param First  The Unicode codepoint of the first character.
        /// \param Second The Unicode codepoint of the second character.
        /// \return The horizontal kerning offset in font units, or zero if no kerning pair exists.
        ZY_INLINE Real32 GetKerning(UInt32 First, UInt32 Second) const
        {
            return static_cast<Real32>(mKerning.FindOrDefault(static_cast<UInt64>(First) << 32 | Second));
        }

        /// \brief Gets the material that renders one of this font's atlas pages.
        ///
        /// \param Page The atlas page, as carried by `Glyph::Page`.
        /// \return The material containing that page's atlas texture.
        ZY_INLINE ConstRetainer<ZyGraphic::Material> GetMaterial(UInt32 Page = 0) const
        {
            ZY_ASSERT(Page < mAtlases.GetSize(), "Font atlas page is out of bounds");

            return mAtlases[Page];
        }

        /// \brief Lays the text out, handing back each glyph where the layout puts it, in font units.
        ///
        /// \param Content  The text string to lay out.
        /// \param Spacing  The horizontal (between characters) and vertical (between lines) spacing adjustments.
        /// \param Callback The callable invoked with the \ref Placement of each glyph, in reading order.
        template<typename Callable>
        void Shape(Text Content, Vector2 Spacing, AnyRef<Callable> Callback) const
        {
            const Real32 LineHeight = GetLineHeight(1.0f) + Spacing.GetY();

            Real32 PenX     = 0.0f;
            Real32 LineY    = 0.0f;
            UInt32 Previous = 0;
            UInt   Offset   = 0;

            while (Offset < Content.GetSize())
            {
                const UInt32 Codepoint = Unicode::Decode(Content, Offset);

                switch (Codepoint)
                {
                case '\r':
                    PenX     = 0.0f;
                    Previous = 0;
                    break;
                case '\n':
                    PenX     = 0.0f;
                    LineY   -= LineHeight;
                    Previous = 0;
                    break;
                default:
                {
                    if (const ConstPtr<Glyph> Glyph = GetGlyph(Codepoint))
                    {
                        if (Previous)
                        {
                            PenX += GetKerning(Previous, Codepoint) + Spacing.GetX();
                        }

                        Callback(Placement {
                            .Local = Glyph->Local + Vector2(PenX, LineY),
                            .Atlas = Glyph->Atlas,
                            .Page  = Glyph->Page
                        });

                        PenX    += Glyph->Advance;
                        Previous = Codepoint;
                    }
                    break;
                }
                }
            }
        }

        /// \brief Computes the bounding rectangle for the given text when rendered at the specified size.
        ///
        /// \param Content The text string to measure.
        /// \param Size    The font size in points.
        /// \param Spacing The horizontal (between characters) and vertical (between lines) spacing adjustments.
        /// \return The bounding rectangle in pixels.
        Rect Enclose(Text Content, Real32 Size, Vector2 Spacing = Vector2()) const
        {
            Rect Bounds = Rect::Zero();

            // The box always holds the origin, so an empty string still measures as a point rather than as nothing.
            Shape(Content, Spacing, [&](ConstRef<Placement> Placement)
            {
                Bounds = Rect::Union(Bounds, Placement.Local);
            });
            return Bounds * Size;
        }

    public:

        /// \see ZyContent::Resource::OnCreate(Ref<ZyEngine::Subsystem::Host>)
        Bool OnCreate(Ref<ZyEngine::Subsystem::Host> Host) override;

        /// \see ZyContent::Resource::OnDelete(Ref<ZyEngine::Subsystem::Host>)
        void OnDelete(Ref<ZyEngine::Subsystem::Host> Host) override;

    private:

        /// \brief The glyphs of the first codepoints, indexed by codepoint.
        using Dense = Array<ConstPtr<Glyph>, 128>;

        /// \brief Finds the glyph of a codepoint, reading the plain table for the ones it covers.
        ///
        /// \param Codepoint The Unicode codepoint to look up.
        /// \return The glyph, or `nullptr` when the font has none for the codepoint.
        ZY_INLINE ConstPtr<Glyph> Find(UInt32 Codepoint) const
        {
            return Codepoint < mDense.GetSize() ? mDense[Codepoint] : mGlyphs.Find(Codepoint);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Metrics mMetrics;
        Glyphs  mGlyphs;
        Kerning mKerning;
        Atlases mAtlases;
        Dense   mDense;
    };
}