using System.Collections.Generic;
using System.IO;
using UnityEditor.AssetImporters;
using UnityEngine;
using UnityEngine.Rendering;

namespace Fluxfall.EditorBridge
{
    [ScriptedImporter(1, "tri")]
    public sealed class FluxTriImporter : ScriptedImporter
    {
        public override void OnImportAsset(AssetImportContext ctx)
        {
            var parts = FluxTriReader.Read(ctx.assetPath);
            string name = Path.GetFileNameWithoutExtension(ctx.assetPath);
            var pipeline = GraphicsSettings.currentRenderPipeline;
            var shader = pipeline != null ? pipeline.defaultShader : Shader.Find("Standard");
            if (shader == null) throw new InvalidDataException("No default lit shader available.");
            var vertices = new List<Vector3>();
            var groups = new List<int[]>();
            var surfaces = new List<Material>();
            foreach (var part in parts)
            {
                int id = part.Key;
                var c = new Color32((byte)(id>>16),(byte)(id>>8),(byte)id,255);
                string key = "surface_" + id.ToString("X6");
                var material = new Material(shader) { name=key };
                foreach (string property in new[]{"_BaseColor","_Color"})
                    if (material.HasProperty(property)) material.SetColor(property,c);
                if (((c.r>225 && c.g<65) || (c.b>220 && c.g>180)) && material.HasProperty("_EmissionColor"))
                {
                    material.EnableKeyword("_EMISSION");
                    material.SetColor("_EmissionColor",((Color)c).linear * 4f);
                }
                ctx.AddObjectToAsset(key,material);
                surfaces.Add(material);
                var indices = new int[part.Value.Count];
                for (int i=0; i<indices.Length; ++i)
                {
                    var p=part.Value[i];
                    indices[i]=vertices.Count;
                    vertices.Add(new Vector3(p.X,p.Y,p.Z));
                }
                groups.Add(indices);
            }

            var mesh = new Mesh { name=name };
            if (vertices.Count > 65535) mesh.indexFormat=IndexFormat.UInt32;
            mesh.SetVertices(vertices);
            mesh.subMeshCount=groups.Count;
            for (int i=0; i<groups.Count; ++i) mesh.SetTriangles(groups[i],i,false);
            mesh.RecalculateNormals();
            mesh.RecalculateBounds();
            ctx.AddObjectToAsset("mesh",mesh);

            var root = new GameObject(name);
            root.AddComponent<MeshFilter>().sharedMesh=mesh;
            root.AddComponent<MeshRenderer>().sharedMaterials=surfaces.ToArray();
            ctx.AddObjectToAsset("root",root);
            ctx.SetMainObject(root);
        }
    }
}
