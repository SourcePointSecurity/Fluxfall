using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;

namespace Fluxfall.EditorBridge
{
    // Independent of Unity so that file, axis and winding checks can run offline.
    public static class FluxTriReader
    {
        public struct Point
        {
            public float X, Y, Z;
            public Point(float x, float y, float z) { X=x; Y=y; Z=z; }
        }

        private static float ReadCm(string token)
        {
            float cm = float.Parse(token, NumberStyles.Float, CultureInfo.InvariantCulture);
            if (float.IsNaN(cm) || float.IsInfinity(cm)) throw new FormatException("Non-finite coordinate");
            return cm * .01f;
        }

        // Each group is a non-indexed triangle list with one RGB surface.
        public static SortedDictionary<int,List<Point>> Read(string path)
        {
            var result = new SortedDictionary<int,List<Point>>();
            int number = 0;
            int[] order = {3,9,6};
            foreach (var row in File.ReadLines(path))
            {
                ++number;
                if (string.IsNullOrWhiteSpace(row)) continue;
                var tokens = row.Split((char[])null, StringSplitOptions.RemoveEmptyEntries);
                try
                {
                    if (tokens.Length != 12) throw new FormatException("Expected RGB and three XYZ triples");
                    int rgb = (byte.Parse(tokens[0],CultureInfo.InvariantCulture)<<16)
                            | (byte.Parse(tokens[1],CultureInfo.InvariantCulture)<<8)
                            | byte.Parse(tokens[2],CultureInfo.InvariantCulture);
                    if (!result.TryGetValue(rgb,out var points))
                        result.Add(rgb,points = new List<Point>());
                    foreach (int i in order)
                        points.Add(new Point(ReadCm(tokens[i+1]), ReadCm(tokens[i+2]), ReadCm(tokens[i])));
                }
                catch (Exception e) when (e is FormatException || e is OverflowException)
                {
                    throw new InvalidDataException(path + " line " + number + " - " + e.Message, e);
                }
            }
            if (result.Count==0) throw new InvalidDataException("Empty mesh " + path);
            return result;
        }
    }
}
